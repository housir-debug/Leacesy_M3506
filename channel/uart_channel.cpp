#include "auxiliary/global_static.h"
#include "auxiliary/signal_bus.h"
#include "uart_protocol.h"
#include "uart_channel.h"
#include "scpi_handle.h"
#include <QSerialPort>
#include <QtEndian>
#include <QTimer>

const QVector<UartChCmd> UartChannelManager::m_initCommands =
{
    {QCmd(JV6xxx::SV), "",false},// query software
    {QCmd(JV6xxx::HV), "",false},// query Hardware
    {JV6xxx::OUTP_OFF, "",false},// Turnoff output
    {JV6xxx::VOLT, QByteArray::fromHex("00 00 00 00"),false},// set cv =0
    {JV6xxx::CURR, QByteArray::fromHex("3f 80 00 00"),false},// set cc =1
    {JV6xxx::IMP, QByteArray::fromHex("00 00 00 00"),false},// set Output impedance =0 -> cv model
    {JV6xxx::OVP, QByteArray::fromHex("41 00 00 00"),false},// set ovp =8
    {JV6xxx::NPLC, QByteArray::fromHex("3f 80 00 00"),false},// set NPLC =1
    {JV6xxx::CurrRANG, QByteArray::fromHex("00"),false},// set A Unit
    {JV6xxx::AverCount, QByteArray::fromHex("01"),false},// set measure average =1
    {JV6xxx::SwePOIN, QByteArray::fromHex("00 01"),false},// set Output impedance step =1
    {JV6xxx::SweTINT, QByteArray::fromHex("37 82 dc bf"),false},// set Tint =1.56e-05
    {JV6xxx::CurrRangTIM, QByteArray::fromHex("42 03 11 68"),false},// set relarge =32.767
};
const QVector<UartChCmd> UartChannelManager::m_commands =
{
    {QCmd(JV6xxx::RVoltage), "",false},// voltage
    {QCmd(JV6xxx::RCurrent), "",false},// current
    {QCmd(JV6xxx::StaREG), "",false},// status
    {QCmd(JV6xxx::RDVMDC), "",false},// dvm
};

void UartChannelManager::initUartchannel(quint8 ch, const QString &portName,qint32 baudRate)
{
    m_serialPort = new QSerialPort(this);
    // Set the data bit to 8 bits, For example: Data5 - Data8
    m_serialPort->setDataBits(QSerialPort::Data8);
    // Not use parity check bits, the upper-level protocol ensures data integrity.
    m_serialPort->setParity(QSerialPort::NoParity);
    // Use 1 stop bit, Mark the end of A data byte
    m_serialPort->setStopBits(QSerialPort::OneStop);
    // HardwareControl: Requires wiring support | SoftwareControl: Applicable only to written text
    m_serialPort ->setFlowControl(QSerialPort::NoFlowControl);
    // setting QSerialPort::Baud38400 and QSerialPort - name
    m_serialPort->setBaudRate(baudRate);
    m_serialPort->setPortName(portName);
    m_channel = ch;

    if (m_serialPort->open(QIODevice::ReadWrite)) {
        connect(m_serialPort, &QSerialPort::readyRead, this, &UartChannelManager::handleReadyRead, Qt::DirectConnection);
        connect(m_serialPort, &QSerialPort::errorOccurred, this, [this]() {
            qCWarning(uartCh)<<"(initUartchannel)Channel_"<<m_channel<<" Error: "<<m_serialPort->errorString();
            }, Qt::DirectConnection);

        m_refreshTimer = new QTimer(this);
        m_refreshTimer->setSingleShot(true);
        m_refreshTimer->setInterval(JV6xxx::POLLING_TIME); // 60ms < target < at will ( >180ms )
        connect(m_refreshTimer,&QTimer::timeout,this,[this]{
            m_timeindex = (m_timeindex + 1) % m_commands.size();
            const UartChCmd &cmd = m_commands[m_timeindex];
            writeFrame(cmd.cmds, cmd.param, cmd.isScpi);
            }, Qt::DirectConnection);

        m_outTimer = new QTimer(this);
        m_outTimer->setSingleShot(true);
        m_outTimer->setInterval(JV6xxx::RES_WAIT_TIME);
        connect(m_outTimer, &QTimer::timeout, this, [this]{
            qCDebug(uartCh)<<"(initUartchannel)Ch_"<<m_channel<<" wait-Response outTime";
            m_timeoutnmb += 1;
            m_waitR = false;
            sendNextCmd();
            }, Qt::DirectConnection);

        // Channel initialization command
        sendInitCommand();
        return;
    }

    qCCritical(uartCh)<<"(initUartchannel)Channel_"<<m_channel<<" Open Uart failed!!!";
}
UartChannelManager::UartChannelManager(QObject *parent):QObject(parent){}
void UartChannelManager::sendInitCommand()
{
    m_initaled = false;
    for(int i=0; i < m_initCommands.size(); i++){
        const UartChCmd& cmd = m_initCommands[i];
        writeFrame(cmd.cmds, cmd.param, cmd.isScpi);
    }

    m_initaled = true;
    sendNextCmd();
}

void UartChannelManager::writeFrame(quint16 cmds, const QByteArray& param,bool isScpi)
{
    if (m_txWaitQueue.size() <= JV6xxx::MAX_QUEUE_CNT){
        m_txWaitQueue.enqueue({cmds, param, isScpi});
        sendNextCmd();
        return;
    }

    qCWarning(uartCh)<<"(writeFrame)sendQuene overflow!";
}
void UartChannelManager::sendNextCmd()
{
    if (m_initaled && !m_waitR){
        if (!m_txWaitQueue.isEmpty()){
            qCDebug(uartCh)<<"(sendNextCmd)Quene up: "<<m_txWaitQueue.size();

            const UartChCmd& cmd = m_txWaitQueue.dequeue();
            quint8 cmdh = static_cast<quint8>(cmd.cmds >> 8);
            quint8 func  = static_cast<quint8>(cmd.cmds & 0xFF);

            quint8 length = 4 + cmd.param.size();  //  Command+Function+Channel+CheckSum  + Parameter
            quint8 checksum = length + cmdh + func + m_channel; // The check code is taken from the lowest 8 bits.
            for (char byte : cmd.param) {checksum += static_cast<quint8>(byte);}

            m_responsebuffer.clear();
            m_responsebuffer.reserve(length + 4);  // Pre-allocation enhances performance
            m_responsebuffer.append(JV6xxx::HEADER_HIGH);
            m_responsebuffer.append(JV6xxx::HEADER_LOW);
            m_responsebuffer.append(length);
            m_responsebuffer.append(cmdh);
            m_responsebuffer.append(func);
            m_responsebuffer.append(m_channel);
            m_responsebuffer.append(cmd.param);
            m_responsebuffer.append(checksum);
            m_responsebuffer.append(JV6xxx::END_MARKER);
            m_serialPort->write(m_responsebuffer);
            qCDebug(uartCh)<<"(sendNextCmd)Ch_"<<m_channel<<" Send: "<<m_responsebuffer.toHex(' ');

            m_waitR = true;
            m_outTimer->start();
            m_isScpi = cmd.isScpi;
            m_resChecked = cmd.cmds;
        } else if(m_timeoutnmb <= m_commands.size()){
            m_refreshTimer->start();
        }
    }
}

// accept response

void UartChannelManager::handleReadyRead()
{
    m_readbuffer.append(m_serialPort->readAll());

    // Normal response processing of the protocol
    if (m_readbuffer.size() >= 3){
        if(static_cast<quint8>(m_readbuffer[0]) == JV6xxx::HEADER_LOW && static_cast<quint8>(m_readbuffer[1]) == JV6xxx::HEADER_HIGH){
            qCDebug(uartCh)<<"(handleReadyRead)Ch_"<<m_channel<<" Received: "<<m_readbuffer.toHex(' ');
            quint8 lengthB = static_cast<quint8>(m_readbuffer[2]);

            if (m_readbuffer.size() >= lengthB + 4){
                if(lengthB >= 4 && static_cast<quint8>(m_readbuffer[lengthB + 3]) == JV6xxx::END_MARKER){
                    quint8 cmd = static_cast<quint8>(m_readbuffer[3]);
                    quint8 func = static_cast<quint8>(m_readbuffer[4]);
                    quint8 ch = static_cast<quint8>(m_readbuffer[5]);
                    m_readparam = m_readbuffer.mid(6, lengthB - 4);// length - Command+Function+Channel+CheckSum

                    quint8 Checksum = lengthB + cmd + func + ch; // The check code is taken from the lowest 8 bits.
                    for (char byte : qAsConst(m_readparam)) {Checksum += static_cast<quint8>(byte);}

                    if(static_cast<quint8>(m_readbuffer[lengthB + 2]) == Checksum){
                        if (cmd != JV6xxx::Error) {
                            quint16 selfCheck = (static_cast<quint16>(cmd) << 8) | func;
                            if (m_resChecked == selfCheck){
                                if (!m_isScpi){
                                    handleNotScpicmd(selfCheck);
                                }else if (ConfigManager::control_Mode == InterSt::CAN){
                                    if (selfCheck == JV6xxx::OUTP_OFF || selfCheck == JV6xxx::OUTP_ON){
                                        emit ChannelBus::instance().to_CanServer(m_channel,0x01,QByteArray(1,static_cast<char>(func)));
                                    }else if (static_cast<quint16>(cmd << 8) == JV6xxx::CalStepOffset) {
                                        emit ChannelBus::instance().to_CanServer(m_channel,0x07,m_readparam);
                                    }else {
                                        emit ChannelBus::instance().to_CanServer(m_channel,selfCheck,m_readparam);
                                    }
                                }else if(func >= JV6xxx::READ){
                                    handleScpiQcmd(selfCheck); // response -> SCPI
                                }else if (static_cast<quint16>(cmd << 8) == JV6xxx::CalStepOffset) {
                                    float shf = qFromBigEndian<float>(m_readparam.constData()); // step = func
                                    ScpiManager::instance().processCHFloatResponse(m_channel,shf);
                                    qCDebug(uartCh)<<"(handleReadyRead)Ch_"<<m_channel<<" step: "<<func<<" CD: "<<shf;
                                }else {
                                    ScpiManager::instance().processCHVoidResponse(m_channel);
                                }

                                m_readbuffer.clear();// One action followed by another, no redundant responses.
                                m_outTimer->stop();
                                m_timeoutnmb = 0;
                                m_waitR = false;
                                sendNextCmd();
                                return; // finish.
                            }

                            qCWarning(uartCh)<<"(handleReadyRead)Ch_"<<m_channel<<" resCheck-NoMatch: "<<m_resChecked<<" | "<<selfCheck;
                            m_readbuffer.clear();
                            return;
                        }

                        QString errstr;
                        switch (func){
                            case JV6xxx::CheckSum_Error:
                                errstr = "JV6xxx::CheckSum Error";
                                break;
                            case JV6xxx::Unknow_Command:
                                errstr = "JV6xxx::Unknow Command";
                                break;
                            case JV6xxx::Unknow_Function:
                                errstr = "JV6xxx::Unknow Function";
                                break;
                            case JV6xxx::Error_Length:
                                errstr = "JV6xxx::Error Length";
                                break;
                            case JV6xxx::Invalid_Parameter:
                                errstr = "JV6xxx::Invalid Parameter";
                                break;
                            case JV6xxx::Illegal_Command:
                                errstr = "JV6xxx::Illegal Command";
                                break;
                            case JV6xxx::Unsupported_Command:
                                errstr = "JV6xxx::Unsupported Command";
                                break;
                            default:
                                errstr = "JV6xxx Other Error";
                                break;
                        }

                        qCDebug(uartCh)<<"(handleErrorcmd)Ch_"<<m_channel<<" Error: "<<errstr;
                        m_readbuffer.clear();
                        return;
                    }

                    qCWarning(uartCh)<<"(handleReadyRead)Ch_"<<m_channel<<" Check-Error!";
                    m_readbuffer.clear();
                    return;
                }

                qCWarning(uartCh)<<"(handleReadyRead)Ch_"<<m_channel<<" END-Error!";
                m_readbuffer.clear();
            }

            return; // Insufficient length; wait to be completed.
        }

        qCWarning(uartCh)<<"(handleReadyRead)Ch_"<<m_channel<<" HEAD-Error: "<<m_readbuffer;
        m_readbuffer.clear();
    }
}

void UartChannelManager::handleNotScpicmd(quint16 cmds)
{
    if (cmds == JV6xxx::OUTP_OFF){
        qCDebug(uartCh)<<"(handleNotScpicmd)Ch_"<<m_channel<<" Output_OFF";
        emit CH_isOutputChanged(false);
        return;
    }else if(cmds == JV6xxx::OUTP_ON){
        qCDebug(uartCh)<<"(handleNotScpicmd)Ch_"<<m_channel<<" Output_ON";
        emit CH_isOutputChanged(true);
        return;
    }

    float shf = m_readparam.size()==4 ? qFromBigEndian<float>(m_readparam.constData()) : 0.0f;

    if (cmds == QCmd(JV6xxx::RVoltage)) {
            qCDebug(uartCh)<<"(handleNotScpicmd)Ch_"<<m_channel<<" QCmd(JV6xxx::RVoltage): "<<shf;
            emit CH_VoltageChanged(shf);
            return;
    }else if(cmds == QCmd(JV6xxx::RCurrent)){
        qCDebug(uartCh)<<"(handleNotScpicmd)Ch_"<<m_channel<<" QCmd(JV6xxx::RCurrent): "<<shf;
        emit CH_CurrentAndUnitChanged(shf);
        return;
    }else if(cmds == QCmd(JV6xxx::RDVMDC)){
        qCDebug(uartCh)<<"(handleNotScpicmd)Ch_"<<m_channel<<" QCmd(JV6xxx::RDVMDC): "<<shf;
        emit CH_DVMDCChanged(shf);
        return;
    }else if (cmds == JV6xxx::VOLT){
        qCDebug(uartCh)<<"(handleNotScpicmd)Ch_"<<m_channel<<" JV6xxx::VOLT: "<<shf;
        emit CH_cvChanged(shf);
        return;
    }else if(cmds == JV6xxx::CURR){
        qCDebug(uartCh)<<"(handleNotScpicmd)Ch_"<<m_channel<<" JV6xxx::CURR: "<<shf;
        emit CH_ccChanged(shf);
        return;
    }else if (cmds == JV6xxx::IMP) {
        qCDebug(uartCh)<<"(handleNotScpicmd)Ch_"<<m_channel<<" JV6xxx::IMP: "<<shf;
        emit CH_impChanged(shf);
        return;
    }else if (cmds == JV6xxx::OVP){
        qCDebug(uartCh)<<"(handleNotScpicmd)Ch_"<<m_channel<<" JV6xxx::OVP: "<<shf;
        emit CH_ovpChanged(shf);
        return;
    }

    int uit = 0; // quint +  / qint +-
    if (m_readparam.size() == 2){
        uit = qFromBigEndian<qint16>(m_readparam.constData());
    }else if (m_readparam.size() == 1){
        uit = static_cast<qint8>(m_readparam[0]);
    }

    if(cmds == QCmd(JV6xxx::StaREG)){
        qCDebug(uartCh)<<"(handleNotScpicmd)Ch_"<<m_channel<<" QCmd(JV6xxx::StaREG): "<<uit;
        emit CH_StatusChanged(uit);
        return;
    }else if (cmds == JV6xxx::CurrRANG) {
        qCDebug(uartCh)<<"(handleNotScpicmd)Ch_"<<m_channel<<" JV6xxx::CurrRANG: "<<uit;
        emit CH_RangeChanged(uit);
        return;
    }

    QString str = ""; QTextStream ss(&str);
    if (m_readparam.size() == 4){
        const quint8* b = reinterpret_cast<const quint8*>(m_readparam.constData());
        ss << b[0] << '.' << b[1] << '.' << b[2] << '.' << b[3];
    }

    if (cmds == QCmd(JV6xxx::SV)) {
        qCDebug(uartCh)<<"(handleNotScpicmd)Ch_"<<m_channel<<" QCmd(JV6xxx::SV): "<<str;
        emit CH_svChanged(str);
        return;
    }else if(cmds == QCmd(JV6xxx::HV)){
        qCDebug(uartCh)<<"(handleNotScpicmd)Ch_"<<m_channel<<" QCmd(JV6xxx::HV): "<<str;
        emit CH_hvChanged(str);
        return;
    }
}
void UartChannelManager::handleScpiQcmd(quint16 cmds)
{
    switch (cmds) {
        // ---------- output -------------
        case QCmd(JV6xxx::OUTP_OFF): // OUPT_STAT
        case QCmd(JV6xxx::OUTPBAND):
        {
            int uit = m_readparam.size() == 1 ? static_cast<qint8>(m_readparam[0]) : 0;
            qCDebug(uartCh)<<"(handleScpiQcmd)Ch_"<<m_channel<<" int: "<<uit;
            ScpiManager::instance().processCHBoolResponse(m_channel,uit!=0);
            break;
        }
        case QCmd(JV6xxx::OUTPMODE):
        case QCmd(JV6xxx::OUTPCOMP):
        // ---------- control -------------
        case QCmd(JV6xxx::EnOVP):
        case QCmd(JV6xxx::EnOCP):
        case QCmd(JV6xxx::SetPON):
        case QCmd(JV6xxx::LoadINDE):
        case QCmd(JV6xxx::LoadOCP):
        case QCmd(JV6xxx::LoadCurrSta):
        case QCmd(JV6xxx::SetOvpMod):
        // ---------- Measure -------------
        case QCmd(JV6xxx::RFSpeed):
        case QCmd(JV6xxx::CurrRANG):
        case QCmd(JV6xxx::SetFUNC):
        case QCmd(JV6xxx::SwePOIN):
        case QCmd(JV6xxx::SweOffPin):
        // ---------- Register -------------
        case QCmd(JV6xxx::StaREG):
        case QCmd(JV6xxx::EnREG):
        case QCmd(JV6xxx::CondREG):
        case QCmd(JV6xxx::ERR):
        case QCmd(JV6xxx::CONF):
        // ---------- calibrate -------------
        case QCmd(JV6xxx::CalStarALL):
        // ---------- Trigger -------------
        case QCmd(JV6xxx::ACQTRIGSOUR):
        case QCmd(JV6xxx::COUN_COMM):
        case QCmd(JV6xxx::SLOP_COMM):
        {
            int uit = 0; // quint +  / qint +-
            if (m_readparam.size() == 4){
                uit = qFromBigEndian<qint32>(m_readparam.constData());
            }else if (m_readparam.size() == 2){
                uit = qFromBigEndian<qint16>(m_readparam.constData());
            }else if (m_readparam.size() == 1){
                uit = static_cast<qint8>(m_readparam[0]);
            }
            qCDebug(uartCh)<<"(handleScpiQcmd)Ch_"<<m_channel<<" int: "<<uit;
            ScpiManager::instance().processCHIntResponse(m_channel,uit);
            break;
        }
        // ---------- setting -------------
        case QCmd(JV6xxx::VOLT):
        case QCmd(JV6xxx::CURR):
        case QCmd(JV6xxx::IMP):
        case QCmd(JV6xxx::OVP):
        case QCmd(JV6xxx::OTP):
        case QCmd(JV6xxx::SetLoadCurr):
        // ---------- control -------------
        case QCmd(JV6xxx::VoltTime):
        case QCmd(JV6xxx::CurrTime):
        case QCmd(JV6xxx::TherTime):
        // ---------- Measure -------------
        case QCmd(JV6xxx::RVoltage):
        case QCmd(JV6xxx::RCurrent):
        case QCmd(JV6xxx::RSCurrent):
        case QCmd(JV6xxx::RBT):
        case QCmd(JV6xxx::RHT):
        case QCmd(JV6xxx::RDVMACDC):
        case QCmd(JV6xxx::RDVMDC):
        case QCmd(JV6xxx::RDVMAC):
        case QCmd(JV6xxx::TMP1):
        case QCmd(JV6xxx::TMP2):
        case QCmd(JV6xxx::TMP3):
        case QCmd(JV6xxx::PCurrHIGH):
        case QCmd(JV6xxx::PCurrLOW):
        case QCmd(JV6xxx::PCurrMAX):
        case QCmd(JV6xxx::PCurrMIN):
        case QCmd(JV6xxx::PDvmHIGH):
        case QCmd(JV6xxx::PDvmLOW):
        case QCmd(JV6xxx::PDvmMAX):
        case QCmd(JV6xxx::PDvmMIN):
        case QCmd(JV6xxx::PVoltHIGH):
        case QCmd(JV6xxx::PVoltLOW):
        case QCmd(JV6xxx::PVoltMAX):
        case QCmd(JV6xxx::PVoltMIN):
        case QCmd(JV6xxx::SweTINT):
        case QCmd(JV6xxx::CurrRangTIM):
        case QCmd(JV6xxx::RArrVOLT):
        case QCmd(JV6xxx::RArrCURR):
        case QCmd(JV6xxx::RArrDVM):
        case QCmd(JV6xxx::RVoltADC):
        case QCmd(JV6xxx::RCurrADC):
        case QCmd(JV6xxx::RSCurrADC):
        case QCmd(JV6xxx::RDvmADC):
        // ---------- Trigger -------------
        case QCmd(JV6xxx::HYST_COMM):
        case QCmd(JV6xxx::LEV_COMM):
        case QCmd(JV6xxx::SOUR_VOLT_TRIG):
        case QCmd(JV6xxx::SOUR_CURR_TRIG):
        case QCmd(JV6xxx::SOUR_RES_TRIG):
        {
            float shf = m_readparam.size()==4 ? qFromBigEndian<float>(m_readparam.constData()) : 0.0f;
            qCDebug(uartCh)<<"(handleScpiQcmd)Ch_"<<m_channel<<" float: "<<shf;
            ScpiManager::instance().processCHFloatResponse(m_channel,shf);
            break;
        }
        // ---------- Register -------------
        case QCmd(JV6xxx::SV):
        case QCmd(JV6xxx::HV):
        case QCmd(JV6xxx::COMREG):
        {
            QString str = ""; QTextStream ss(&str);
            if (m_readparam.size() == 4){
                const quint8* b = reinterpret_cast<const quint8*>(m_readparam.constData());
                ss << b[0] << '.' << b[1] << '.' << b[2] << '.' << b[3];
            }
            qCDebug(uartCh)<<"(handleScpiQcmd)Ch_"<<m_channel<<" String: "<<str;
            ScpiManager::instance().processCHStringResponse(m_channel,str);
            break;
        }
        default:
            qCWarning(uartCh)<<"(handleScpiQcmd)Ch_"<<m_channel<<" not expect cmd: "<<cmds;
            ScpiManager::instance().processCHVoidResponse(m_channel);
            break;
    }
}
