#include "auxiliary/global_static.h"
#include "auxiliary/signal_bus.h"
#include "channel/uart_protocol.h"
#include "can_server.h"
#include <QSocketNotifier>
#include <sys/ioctl.h>
#include <net/if.h>
#include <unistd.h>
#include <fcntl.h>

void CanServerManager::sendFrame(quint8 ch,quint16 uart,const QByteArray &param)
{
    if (m_sendQueue.size() <= JV6xxx::MAX_QUEUE_CNT){
        bool isCmd = false;
        quint32 cmf = 0;

        quint16 caluart = uart & 0xFF00;
        if (caluart == JV6xxx::CalStepOffset){
            quint32 other = static_cast<quint32>(m_uartToCan.value(JV6xxx::CalStepOffset)) << 8;
            quint8 step = uart & 0xFF;
            cmf = other | step;
            isCmd = true;
        }else{
            cmf = m_uartToCan.value(uart); // default 0
            isCmd = (cmf != 0);
        }

        if (isCmd){
            QByteArray data;
            data.append(static_cast<char>(ch & 0xFF));
            data.append(static_cast<char>((cmf >> 16) & 0xFF));
            data.append(static_cast<char>((cmf >> 8) & 0xFF));
            data.append(static_cast<char>(cmf & 0xFF));

            QByteArray paddedParam(4, 0);
            int copyLen = qMin(param.size(), 4); // Right-aligned, 0 added in front
            memcpy(paddedParam.data() + (4 - copyLen), param.data(), copyLen);
            data.append(paddedParam);

            struct can_frame frame;
            frame.can_id = ConfigManager::s_CANid.load();
            frame.can_dlc = data.size();
            memcpy(frame.data, data.constData(), data.size());

            qCDebug(canSer)<<"(CanServerManager)Sent Data: "<<data.toHex()<<", QueueRemain: "<<m_sendQueue.size();
            if (m_sendQueue.isEmpty()) {m_writeNotifier->setEnabled(true);}
            m_sendQueue.enqueue(frame);
            return;
        }

        qCWarning(canSer)<<"(sendFrame)not Support uart command!!!";
        return;
    }

    qCWarning(canSer)<<"(sendFrame)Send queue overflow!!!";
    return;
}
void CanServerManager::changeBaudRate()
{
    if (OpeningCanN()) { // reset canBaud
        ConfigManager::saveNewValue(ConfAddress::CanBaud,ConfigManager::s_canBaudIndex);
        emit ChannelBus::instance().interAcUpdate(InterSt::CAN);
    }
}

CanServerManager::CanServerManager(QObject *parent): QObject(parent)
{
    if (OpeningCanN() && createSocket()) {
        connect(m_readNotifier, &QSocketNotifier::activated,this, [this](){
            m_readNotifier->setEnabled(false);
            struct can_frame frame;

            while (true) {
                ssize_t nbytes = read(m_socketFd, &frame, sizeof(frame));

                if (nbytes == sizeof(frame)) { // always 16Bytes
                    QByteArray data(reinterpret_cast<const char*>(frame.data), frame.can_dlc);
                    qCDebug(canSer)<<"(CanServerManager)Received Data: "<<data.toHex(' ');

                    if (frame.can_id == 0 || frame.can_id == ConfigManager::s_CANid.load()){
                        if (frame.can_dlc == 8 && ConfigManager::isInteRemote(InterSt::CAN)){
                            processFrame(data);
                        }else{
                            sendFrame(0xff,0xffff,""); // error Response
                        }
                    }

                    continue;
                }else if(nbytes < 0 && errno != EAGAIN && errno != EWOULDBLOCK){
                    qCWarning(canSer)<<"(CanServerManager)Read error: "<<strerror(errno);
                }

                break;
            }

            m_readNotifier->setEnabled(true);
            }, Qt::DirectConnection);
        connect(m_writeNotifier, &QSocketNotifier::activated,this, [this](){
            m_writeNotifier->setEnabled(false);

            while (!m_sendQueue.isEmpty()) {
                const struct can_frame &frame = m_sendQueue.head();
                ssize_t sent = write(m_socketFd, &frame, sizeof(frame));

                if (sent == sizeof(frame)) {
                    m_sendQueue.dequeue();
                    continue;
                }else if(sent < 0 && errno != EAGAIN && errno != EWOULDBLOCK){
                    qCWarning(canSer)<<"(CanServerManager)Write error: "<<strerror(errno);
                }

                break;
            }}, Qt::DirectConnection); // not enable writeNotifier
    }
}
CanServerManager& CanServerManager::instance()
{
    static CanServerManager inst;
    return inst;
}
void CanServerManager::stop()
{
    if (m_readNotifier) {
        m_readNotifier->setEnabled(false);
    }

    if (m_writeNotifier) {
        m_writeNotifier->setEnabled(false);
    }

    if (m_socketFd >= 0) {
        shutdown(m_socketFd, SHUT_RDWR);
        close(m_socketFd);
        m_socketFd = -1;
    }
}

bool CanServerManager::OpeningCanN()
{
    QStringList commands;
    commands << QString("ip link set %1 down").arg(m_interface);
    commands << QString("ip link set %1 txqueuelen 1000").arg(m_interface);
    commands << QString("ip link set %1 type can bitrate %2 restart-ms 18 fd off loopback off")
                .arg(m_interface).arg(ChannelBus::m_CanBaudRates[ConfigManager::s_canBaudIndex]);
    commands << QString("ip link set %1 up").arg(m_interface);

    for (const QString &cmd : qAsConst(commands)) {
        if (system(cmd.toUtf8().constData()) != 0) {
            qCCritical(canSer)<<"(OpeningCanN)Command failed: "<<cmd;
            return false;
        }
    }

    return true;
}
bool CanServerManager::createSocket()
{
    m_socketFd = socket(PF_CAN, SOCK_RAW, CAN_RAW);
    if (m_socketFd < 0) {
        qCCritical(canSer)<<"(createSocket)Failed to create CAN socket: "<<strerror(errno);
        return false;
    }

    struct ifreq ifr;
    strncpy(ifr.ifr_name, m_interface.toUtf8().constData(), IFNAMSIZ - 1);
    ifr.ifr_name[IFNAMSIZ - 1] = '\0';

    if (ioctl(m_socketFd, SIOCGIFINDEX, &ifr) < 0) {
        qCCritical(canSer)<<"(createSocket)Failed to get interface index: "<<strerror(errno);
        close(m_socketFd);
        m_socketFd = -1;
        return false;
    }

    struct sockaddr_can addr{};
    addr.can_family = AF_CAN;
    addr.can_ifindex = ifr.ifr_ifindex;

    if (bind(m_socketFd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        qCCritical(canSer)<<"(createSocket)Failed to bind socket: "<<strerror(errno);
        close(m_socketFd);
        m_socketFd = -1;
        return false;
    }

    // Set non-blocking mode
    int flags = fcntl(m_socketFd, F_GETFL, 0);
    if (fcntl(m_socketFd, F_SETFL, flags | O_NONBLOCK) < 0) {
        qCCritical(canSer)<<"(createSocket)Failed to set non-blocking mode: "<<strerror(errno);
        close(m_socketFd);
        m_socketFd = -1;
        return false;
    }

    int sndbuf = 1024 * 1024;  // send buffer -> 1MB = 62500frame
    setsockopt(m_socketFd, SOL_SOCKET, SO_SNDBUF, &sndbuf, sizeof(sndbuf));

    int rcvbuf = 1024 * 1024;  // receive buffer -> 1MB = 62500frame
    setsockopt(m_socketFd, SOL_SOCKET, SO_RCVBUF, &rcvbuf, sizeof(rcvbuf));
    // The event loop's operation of handling other events also leads to timeout receive buffer overflow.

    int recv_own_msgs = 0;
    // {0 false | 1 true} Return directly to the receiving buffer
    setsockopt(m_socketFd, SOL_CAN_RAW, CAN_RAW_RECV_OWN_MSGS,&recv_own_msgs, sizeof(recv_own_msgs));

    m_readNotifier = new QSocketNotifier(m_socketFd, QSocketNotifier::Read, this);
    m_readNotifier->setEnabled(true);

    m_writeNotifier = new QSocketNotifier(m_socketFd, QSocketNotifier::Write, this);
    m_writeNotifier->setEnabled(false);
    // Initially disabled, enabled only when there is data.

    return true;
}
void CanServerManager::processFrame(const QByteArray &data)
{
    quint32 caninf = (static_cast<quint32>(data[1]) << 8) | (static_cast<quint32>(data[2]));
    if (caninf != 0x1062){
        caninf = (static_cast<quint32>(data[1]) << 16) | (static_cast<quint32>(data[2]) << 8) | (static_cast<quint32>(data[3]));
    }

    quint16 cmds = m_canToUart.value(caninf); // default 0
    quint8 ch = static_cast<quint8>(data[0]);

    switch (cmds){
        // ---------- output -------------
        case JV6xxx::OUTP_OFF:{
            quint16 opcmds = JV6xxx::OUTP_OFF | static_cast<quint8>(data[7]); // 8 byte last byte
            qCDebug(canSer)<<"(processFrame)void-param, outpcmd: "<<opcmds;
            ChannelBus::instance().to_Channel(ch,opcmds,"",true);
            return;
        }
        case QCmd(JV6xxx::OUTP_OFF):
        case QCmd(JV6xxx::OUTPBAND):
        case QCmd(JV6xxx::OUTPCOMP):
        // ---------- setting -------------
        case QCmd(JV6xxx::VOLT):
        case QCmd(JV6xxx::CURR):
        case QCmd(JV6xxx::IMP):
        case QCmd(JV6xxx::OVP):
        case QCmd(JV6xxx::OTP):
        case QCmd(JV6xxx::SetLoadCurr):
        // ---------- control -------------
        case QCmd(JV6xxx::EnLOAD):
        case QCmd(JV6xxx::EnOVP):
        case QCmd(JV6xxx::EnOCP):
        case QCmd(JV6xxx::EnOTP):
        case QCmd(JV6xxx::EnIMPE):
        case QCmd(JV6xxx::SetPON):
        case QCmd(JV6xxx::LoadINDE):
        case QCmd(JV6xxx::LoadOCP):
        // ---------- Measure -------------
        case QCmd(JV6xxx::AverCount):
        case QCmd(JV6xxx::RVoltage):
        case QCmd(JV6xxx::RCurrent):
        case QCmd(JV6xxx::RSCurrent):
        case QCmd(JV6xxx::RBT):
        case QCmd(JV6xxx::RHT):
        case QCmd(JV6xxx::RDVMACDC):
        case QCmd(JV6xxx::RDVMDC):
        case QCmd(JV6xxx::RFSpeed):
        case QCmd(JV6xxx::TMP1):
        case QCmd(JV6xxx::TMP2):
        case QCmd(JV6xxx::TMP3):
        case QCmd(JV6xxx::RDVMAC):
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
        // ---------- Register -------------
        case QCmd(JV6xxx::StaREG):
        case QCmd(JV6xxx::EnREG):
        case QCmd(JV6xxx::CondREG):
        case QCmd(JV6xxx::ERR):
        case JV6xxx::ERR:
        case QCmd(JV6xxx::SV):
        case QCmd(JV6xxx::HV):
        // ---------- Trigger -------------
        case JV6xxx::ABOR:
        case JV6xxx::SEQ1TRIG:
        case JV6xxx::SEQ2TRIG:
        case QCmd(JV6xxx::ACQTRIGSOUR):
        case QCmd(JV6xxx::COUN_COMM):
        case QCmd(JV6xxx::HYST_COMM):
        case QCmd(JV6xxx::LEV_COMM):
        case QCmd(JV6xxx::SLOP_COMM):
        case QCmd(JV6xxx::SOUR_VOLT_TRIG):
        case QCmd(JV6xxx::SOUR_CURR_TRIG):
        case QCmd(JV6xxx::SOUR_RES_TRIG):
        // ---------- calibrate -------------
        case JV6xxx::CalInit:
        case JV6xxx::CalRestore:
        case JV6xxx::CalSave:
        case QCmd(JV6xxx::CalStarALL):
        case JV6xxx::CalStarALL:
        case JV6xxx::CalStarADC:
        case JV6xxx::CalStarDAC:{
            qCDebug(canSer)<<"(processFrame)void-param";
            ChannelBus::instance().to_Channel(ch,cmds,"",true);
            return;
        }
        // ---------- output -------------
        case JV6xxx::OUTPBAND:
        case JV6xxx::OUTPCOMP:
        // ---------- control -------------
        case JV6xxx::EnLOAD:
        case JV6xxx::EnOVP:
        case JV6xxx::EnOCP:
        case JV6xxx::EnOTP:
        case JV6xxx::EnIMPE:
        case JV6xxx::SetPON:
        case JV6xxx::LoadINDE:
        case JV6xxx::LoadOCP:
        // ---------- Measure -------------
        case JV6xxx::SetFUNC:
        // ---------- Trigger -------------
        case JV6xxx::INIT:
        case JV6xxx::CONT:
        case JV6xxx::ACQTRIGSOUR:
        case JV6xxx::SLOP_COMM:{
            QByteArray one  = data.mid(7);
            qCDebug(canSer)<<"(processFrame)one-param: "<<one;
            ChannelBus::instance().to_Channel(ch,cmds,one,true);
            return;
        }
        case JV6xxx::COUN_COMM:{
            QByteArray two  = data.mid(6);
            qCDebug(canSer)<<"(processFrame)two-param: "<<two;
            ChannelBus::instance().to_Channel(ch,cmds,two,true);
            return;
        }
        // ---------- setting -------------
        case JV6xxx::VOLT:
        case JV6xxx::CURR:
        case JV6xxx::IMP:
        case JV6xxx::OVP:
        case JV6xxx::OTP:
        case JV6xxx::SetLoadCurr:
        // ---------- Measure -------------
        case JV6xxx::AverCount:
        // ---------- Trigger -------------
        case JV6xxx::HYST_COMM:
        case JV6xxx::LEV_COMM:
        case JV6xxx::SOUR_VOLT_TRIG:
        case JV6xxx::SOUR_CURR_TRIG:
        case JV6xxx::SOUR_RES_TRIG:{
            QByteArray four = data.mid(4);
            qCDebug(canSer)<<"(processFrame)four-param: "<<four;
            ChannelBus::instance().to_Channel(ch,cmds,four,true);
            return;
        }
        // ---------- calibrate -------------
        case JV6xxx::CalStepOffset:{
            quint8 step = static_cast<quint8>(data[3]);
            if (step <= JV6xxx::CalStepItemMax){
                QByteArray four = data.mid(4);
                qCDebug(canSer)<<"(processFrame)four-param: "<<four<<",step: "<<step;
                quint16 calcmds = JV6xxx::CalStepOffset | step; // calibrate_step
                ChannelBus::instance().to_Channel(ch,calcmds,four,true);
            }
            return;
        };
        default:{
            qCWarning(canSer)<<"(processFrame)error case: "<<cmds;
            return;
        }
    }

}

const QHash<quint32, quint16> CanServerManager::m_canToUart =
{
    // output
    {0x036001, QCmd(JV6xxx::OUTP_OFF)},
    {0x106001, JV6xxx::OUTP_OFF},
    {0x107006, JV6xxx::OUTPBAND},
    {0x037006, QCmd(JV6xxx::OUTPBAND)},
    {0x107007, JV6xxx::OUTPCOMP},
    {0x037007, QCmd(JV6xxx::OUTPCOMP)},
    // setting
    {0x036002, QCmd(JV6xxx::VOLT)},
    {0x016002, JV6xxx::VOLT},
    {0x036003, QCmd(JV6xxx::CURR)},
    {0x106003, JV6xxx::CURR},
    {0x036004, QCmd(JV6xxx::IMP)},
    {0x106004, JV6xxx::IMP},
    {0x036005, QCmd(JV6xxx::OVP)},
    {0x106005, JV6xxx::OVP},
    {0x036006, QCmd(JV6xxx::OTP)},
    {0x106006, JV6xxx::OTP},
    {0x036040, QCmd(JV6xxx::SetLoadCurr)},
    {0x106040, JV6xxx::SetLoadCurr},
    // control
    {0x036007, QCmd(JV6xxx::EnLOAD)},
    {0x106007, JV6xxx::EnLOAD},
    {0x036008, QCmd(JV6xxx::EnOVP)},
    {0x106008, JV6xxx::EnOVP},
    {0x036009, QCmd(JV6xxx::EnOCP)},
    {0x106009, JV6xxx::EnOCP},
    {0x03600A, QCmd(JV6xxx::EnOTP)},
    {0x10600A, JV6xxx::EnOTP},
    {0x03600B, QCmd(JV6xxx::EnIMPE)},
    {0x10600B, JV6xxx::EnIMPE},
    {0x03600C, QCmd(JV6xxx::SetPON)},
    {0x10600C, JV6xxx::SetPON},
    {0x036041, QCmd(JV6xxx::LoadINDE)},
    {0x106041, JV6xxx::LoadINDE},
    {0x036042, QCmd(JV6xxx::LoadOCP)},
    {0x106042, JV6xxx::LoadOCP},
    // measurement
    {0x03600D, QCmd(JV6xxx::AverCount)},
    {0x10600D, JV6xxx::AverCount},

    {0x03600E, QCmd(JV6xxx::RVoltage)},
    {0x03600F, QCmd(JV6xxx::RCurrent)},
    {0x036010, QCmd(JV6xxx::RSCurrent)},
    {0x036011, QCmd(JV6xxx::RBT)},
    {0x036012, QCmd(JV6xxx::RHT)},
    {0x036013, QCmd(JV6xxx::RDVMACDC)},
    {0x036014, QCmd(JV6xxx::RDVMDC)},
    {0x036015, QCmd(JV6xxx::RFSpeed)},

    {0x036029, QCmd(JV6xxx::TMP1)},
    {0x03602A, QCmd(JV6xxx::TMP2)},
    {0x03602B, QCmd(JV6xxx::TMP3)},

    {0x03601E, QCmd(JV6xxx::RDVMAC)},

    {0x106030, JV6xxx::SetFUNC},
    {0x036031, QCmd(JV6xxx::PCurrHIGH)},
    {0x036032, QCmd(JV6xxx::PCurrLOW)},
    {0x036033, QCmd(JV6xxx::PCurrMAX)},
    {0x036034, QCmd(JV6xxx::PCurrMIN)},
    {0x036035, QCmd(JV6xxx::PDvmHIGH)},
    {0x036036, QCmd(JV6xxx::PDvmLOW)},
    {0x036037, QCmd(JV6xxx::PDvmMAX)},
    {0x036038, QCmd(JV6xxx::PDvmMIN)},
    {0x036039, QCmd(JV6xxx::PVoltHIGH)},
    {0x03603a, QCmd(JV6xxx::PVoltLOW)},
    {0x03603b, QCmd(JV6xxx::PVoltMAX)},
    {0x03603c, QCmd(JV6xxx::PVoltMIN)},
    // register
    {0x036016, QCmd(JV6xxx::StaREG)},
    {0x036017, QCmd(JV6xxx::EnREG)},
    {0x036018, QCmd(JV6xxx::CondREG)},
    {0x036019, QCmd(JV6xxx::ERR)},
    {0x10601A, JV6xxx::ERR},
    {0x03601B, QCmd(JV6xxx::SV)},
    {0x03601C, QCmd(JV6xxx::HV)},
    // trigger
    {0x107000, JV6xxx::ABOR},
    {0x107001, JV6xxx::INIT},
    {0x107002, JV6xxx::CONT},
    {0x107003, JV6xxx::SEQ1TRIG},
    {0x107004, JV6xxx::SEQ2TRIG},
    {0x107005, JV6xxx::ACQTRIGSOUR},
    {0x037005, QCmd(JV6xxx::ACQTRIGSOUR)},
    {0x107011, JV6xxx::COUN_COMM},
    {0x037011, QCmd(JV6xxx::COUN_COMM)},
    {0x107021, JV6xxx::HYST_COMM},
    {0x037021, QCmd(JV6xxx::HYST_COMM)},
    {0x107031, JV6xxx::LEV_COMM},
    {0x037031, QCmd(JV6xxx::LEV_COMM)},
    {0x107041, JV6xxx::SLOP_COMM},
    {0x037041, QCmd(JV6xxx::SLOP_COMM)},
    {0x037050, QCmd(JV6xxx::SOUR_VOLT_TRIG)},
    {0x107050, JV6xxx::SOUR_VOLT_TRIG},
    {0x037051, QCmd(JV6xxx::SOUR_CURR_TRIG)},
    {0x107051, JV6xxx::SOUR_CURR_TRIG},
    {0x037052, QCmd(JV6xxx::SOUR_RES_TRIG)},
    {0x107052, JV6xxx::SOUR_RES_TRIG},
    // calibrate
    {0x106102, JV6xxx::CalInit},
    {0x106103, JV6xxx::CalRestore},
    {0x106104, JV6xxx::CalSave},
    {0x036105, QCmd(JV6xxx::CalStarALL)},
    {0x106106, JV6xxx::CalStarALL},
    {0x106107, JV6xxx::CalStarADC},
    {0x106108, JV6xxx::CalStarDAC},
    {0x1062,   JV6xxx::CalStepOffset},
    // error
    {0xffffff,0xffff},
};
const QHash<quint16, quint32> CanServerManager::m_uartToCan = []
{
    QHash<quint16, quint32> reverse;
    for (auto it = m_canToUart.constBegin(); it != m_canToUart.constEnd(); ++it) {
        reverse.insert(it.value(), it.key());
    }
    return reverse;
}();


