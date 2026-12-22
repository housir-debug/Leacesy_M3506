/**
 * @brief LAN-VXI11 接口管理器
 * VXI-PORT 接口初始化、解析/构建RPC-VXI11协议命令、获取SCPI响应并应答
 *
 * @details 模块详情
 * - 支持裸 socket-PORT 访问，同时支持 UDP、TCP 两种协议
 * - 支持 RPC 自动寻址与 VXI11 访问
 *      1、RPCbind 获取注册 VXI11 服务，同时支持 UDP、TCP 两种协议
 *      2、使用 RPC-xdr 自动进行序列化、以及反序列化
 *      3、实现 VXI-11 命令对应处理逻辑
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
#include <QThread>
#include <QObject>
#include <rpc/rpc.h>

class QTcpServer;
class QTcpSocket;
class QUdpSocket;
class vxi11_server : public QObject
{
    Q_OBJECT
private:
    class RpcThread : public QThread {
    protected:
        void run() override {
            svc_run(); // Block Thread
        }
    };
    RpcThread* m_rpcThread{nullptr};

    QUdpSocket* m_sockUdp{nullptr};
    QTcpServer* m_sockTcp{nullptr};
    QList<QTcpSocket*> m_clients;

    QByteArray m_respbuffer;
    QByteArray m_readbuffer;

    explicit vxi11_server(QObject *parent = nullptr);
    ~vxi11_server() = default;
    Q_DISABLE_COPY(vxi11_server)

public:
    static vxi11_server& instance();
    void stop();

    SVCXPRT* m_transpUdp = nullptr;
    SVCXPRT* m_transpTcp = nullptr;

    QList<int> m_activeLinks;
    int m_lockLinkId = -1;
    int m_newLinkId = 0;
    QByteArray m_tempbuffer;
};
