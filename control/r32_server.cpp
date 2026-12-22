#include "auxiliary/global_static.h"
#include "auxiliary/signal_bus.h"
#include "channel/scpi_handle.h"
#include "r32_server.h"
#include <QSerialPort>

void UartServerManager::changeBaudRate()
{
    if (m_uartServer->setBaudRate(ChannelBus::m_RS232BaudRates[ConfigManager::s_rs232BaudIndex])) {
        ConfigManager::saveNewValue(ConfAddress::R23Baud,ConfigManager::s_rs232BaudIndex);
        emit ChannelBus::instance().interAcUpdate(InterSt::RS232);
    }
}

UartServerManager::UartServerManager(QObject *parent): QObject(parent)
{
    m_uartServer  = new QSerialPort(this);
    // Set the data bit to 8 bits, For example: Data5 - Data8
    m_uartServer->setDataBits(QSerialPort::Data8);
    // Not use parity check bits, the upper-level protocol ensures data integrity.
    m_uartServer->setParity(QSerialPort::NoParity);
    // Use 1 stop bit, Mark the end of A data byte
    m_uartServer->setStopBits(QSerialPort::OneStop);
    // HardwareControl: Requires wiring support | SoftwareControl: Applicable only to written text
    m_uartServer ->setFlowControl(QSerialPort::NoFlowControl);
    m_uartServer->setBaudRate(ChannelBus::m_RS232BaudRates[ConfigManager::s_rs232BaudIndex]);
    m_uartServer->setPortName("/dev/ttyS1");

    if (m_uartServer->open(QIODevice::ReadWrite)) {
        connect(m_uartServer, &QSerialPort::errorOccurred, this, [this]() {
            qCWarning(r32Ser)<<"(UartServerManager)Occur Error: "<<m_uartServer->errorString();
            }, Qt::DirectConnection);
        connect(m_uartServer, &QSerialPort::readyRead,  this, [this](){
            // Test progressing
            /*if (m_readbuffer.size() >= 1024) { // 1KB
                qint64 elapsed = m_testTimer.elapsed(); // ms
                double speedKBps =  (1024 * 1000.0) / (elapsed * 1024);
                double speedBps = 1024 * 1000.0 / elapsed;

                qCDebug(uart_server) << "\n" << QString(
                    "Loopback Test Result:"
                    "Time elapsed: %1 ms"
                    "Speed: %2 KB/s (%3 bps)"
                ).arg(elapsed).arg(speedKBps, 0, 'f', 2).arg(speedBps * 8, 0, 'f', 0);

                m_readbuffer.clear();
            }*/

            if (ConfigManager::isInteRemote(InterSt::RS232)){
                m_readbuffer = m_uartServer->readAll();
                qCDebug(r32Ser)<<"(UartServerManager)SCPI-Commend: "<< m_readbuffer;

                m_responsebuffer = ScpiManager::instance().processCommand(m_readbuffer);
                if (!m_responsebuffer.isEmpty()){m_uartServer->write(m_responsebuffer);}
                qCDebug(r32Ser)<<"(UartServerManager)SCPI-Response: "<<m_responsebuffer;
            }else{
                QByteArray errMsg = "Device on Other inter_Remote mode!";
                m_uartServer->write(errMsg);
            }}, Qt::DirectConnection);

        // Test progressing
        /*qCDebug(r32Ser)<<"(startLoopbackTest)Starting Loopback Test.";
        QByteArray testData(1024, 0);

        m_testTimer.start();
        m_uartServer->write(testData);*/
        return;
    }

    qCCritical(r32Ser)<<"(UartServerManager)Open RS232-Uart failed!!!";
}
UartServerManager& UartServerManager::instance()
{
    static UartServerManager inst;
    return inst;
}
void UartServerManager::stop()
{
    if (m_uartServer && m_uartServer->isOpen()) {
        m_uartServer->close();
    }
}
