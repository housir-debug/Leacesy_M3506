/**
 * @brief UART - Channel 管理器
 * Uart 通道初始化、发送/监听-数据、命令/应答-转发
 *
 * @details 模块详情
 * - 初始化绑定指定串口，发送下位机初始化序列
 * - 一收一发机制：
 *      1、外部事件挂起，事件命令进入待发送队列;
 *      2、当串口绑定成功并且非等待应答时，物理发送一条命令，启动超时定时器;
 *      3、严格应答解析，精准分配进入对应处理逻辑;
 *      4、当收到正确应答并处理结束，自动发送一下条命令;
 *      5、当错误应答或者无应答时，超时触发，超时次数累加，自动发送下一条命令;
 *      6、当队列无待发送命令且超时次数小于初始化队列大小，启动轮寻定时器;
 *      7、轮寻触发，自动发送轮换列表下一条命令;
 *      8、当超时次数大于初始化队列大小，则不再启动轮寻;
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
#include <QQueue>
#include <QObject>
struct UartChCmd
{
    quint16 cmds{0};
    QByteArray param{""};
    bool isScpi{false};
};

class QTimer;
class QSerialPort;
class UartChannelManager : public QObject
{
    Q_OBJECT

signals:/* channel -> UI (n vs n) */
    void CH_svChanged(const QString &ver);
    void CH_hvChanged(const QString &ver);
    void CH_VoltageChanged(float voltage);
    void CH_CurrentAndUnitChanged(float current);
    void CH_isOutputChanged(bool status);
    void CH_RangeChanged(quint8 range);
    void CH_StatusChanged(quint16 status);
    void CH_cvChanged(float cv);
    void CH_ccChanged(float cc);
    void CH_ovpChanged(float ovp);
    void CH_impChanged(float imp);
    void CH_DVMDCChanged(float voltage);

private:
    static const QVector<UartChCmd> m_initCommands;
    static const QVector<UartChCmd> m_commands;
    QQueue<UartChCmd> m_txWaitQueue;

    QSerialPort *m_serialPort{nullptr};
    QTimer *m_refreshTimer{nullptr};
    QTimer *m_outTimer{nullptr};

    bool m_initaled{false};
    quint8 m_channel{0};
    int m_timeoutnmb{0};
    int m_timeindex{0};

public:
    void initUartchannel(quint8 ch, const QString &portName,qint32 baudRate);
    void sendInitCommand();

    void writeFrame(quint16 cmds, const QByteArray& param,bool isScpi);
    explicit UartChannelManager(QObject *parent = nullptr);
    ~UartChannelManager() = default;;

private:
    void sendNextCmd();
    QByteArray m_responsebuffer;

    bool m_waitR{false};
    bool m_isScpi{false};
    quint16 m_resChecked{0};

    QByteArray m_readbuffer;
    QByteArray m_readparam;
    void handleReadyRead();

    void handleNotScpicmd(quint16 cmds);
    void handleScpiQcmd(quint16 cmds);
};
