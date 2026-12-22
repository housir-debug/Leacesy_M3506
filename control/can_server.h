/**
 * @brief CAN接口管理器
 * Can 接口初始化、发送/监听-数据、命令/应答-转发
 * 单设备模式： 接收匹配自身ID的信息，并以自身ID作为canid返回应答响应
 * ##多设备模式： 接收匹配自身ID的信息，并以自身ID+通道号作为canid返回应答响应
 *
 * @details 模块详情
 * - 使用 socket 绑定目标 CAN 系统网络接口
 * - 接收： 格式校验，命令转换，信号发送
 * - 发送： 信号接收，命令转换，命令构建
 *
 * @note 注意提示
 *  1、信号转发/接收（而非直调），模块自身不被阻塞，模块承载性能上限最高（限制全通道、单通道）;
 *  2、信号接收，天然线程安全、事件分开（不用加锁，天然避免同一时间多个事件直调，导致事件合并混淆）;
 *  3、信号自带通道号并绑定对应数据，虽不确保响应顺序，但数据并不会混淆（收益大于弊端）;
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
#include <QHash>
#include <QQueue>
#include <QObject>
#include <linux/can/raw.h>

class QSocketNotifier;
class CanServerManager : public QObject
{
    Q_OBJECT

private:
    static const QHash<quint32, quint16> m_canToUart;
    static const QHash<quint16, quint32> m_uartToCan;
    QQueue<can_frame> m_sendQueue;

    QSocketNotifier *m_writeNotifier{nullptr};
    QSocketNotifier *m_readNotifier{nullptr};
    QString m_interface{"can0"};
    int m_socketFd{-1};

    bool OpeningCanN();
    bool createSocket();
    void processFrame(const QByteArray &data);

    explicit CanServerManager(QObject *parent = nullptr);
    ~CanServerManager() = default;
    Q_DISABLE_COPY(CanServerManager)

public:
    void sendFrame(quint8 ch,quint16 uart,const QByteArray &param);
    static CanServerManager& instance();
    void changeBaudRate();
    void stop();
};






