/**
 * @brief RS-232接口管理器
 * RS-232 接口初始化、发送/监听-SCPI指令、获取SCPI响应并应答
 *
 * @par 修改记录
 * - 2026-12-24 初始记录，基本功能已实现
 *
 * @version    1.0.0
 * @date       2026-12-24
 * @author     Ryan <rykerinter@gmail.com>
 * @copyright  Copyright (c) 2026 Leacesy. All rights reserved.
 */

#pragma once
#include <QObject>
//#include <QElapsedTimer>

class QSerialPort;
class UartServerManager : public QObject
{
    Q_OBJECT

private:
    QByteArray m_readbuffer;
    QByteArray m_responsebuffer;
    //QElapsedTimer m_testTimer;
    QSerialPort *m_uartServer{nullptr};

    explicit UartServerManager(QObject *parent = nullptr);
    ~UartServerManager() = default;
    Q_DISABLE_COPY(UartServerManager)

public:
    static UartServerManager& instance();
    void changeBaudRate();
    void stop();
};
