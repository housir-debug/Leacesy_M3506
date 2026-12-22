/**
 * @brief LAN-Web 接口管理器
 * Web-PORT 接口初始化、推送网页、读取系统数据、获取SCPI响应并应答、添加/删除模型文件
 *
 * @details 模块详情
 * - 支持正常浏览器访问，支持 HTML、CSS、JavaScript
 * - 支持 TCP-HTTP、WebSocket 两种协议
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
#include <QObject>

class QTcpSocket;
class QTcpServer;
class QWebSocket;
class QWebSocketServer;
class WebServerManager : public QObject
{
    Q_OBJECT

private:
    static const QHash<QString, QString> m_mimeTypes;
    static const QHash<QString, QString> m_staticFiles;

    using ApiHandler = std::function<void(QTcpSocket*)>;
    QHash<QString, ApiHandler> m_apiRoutes;
    QHash<QString, QByteArray> m_fileCache;

    void sendHttpResponse(QTcpSocket *client, const QByteArray &content,
        const QString &contentType = "text/html",int statusCode = 200);
    void setupHTTPRoutes();

    QTcpServer *m_httpServer{nullptr};
    QList<QTcpSocket*> m_clients;
    QByteArray m_readbuffer;

    using WebHandler = std::function<void(QWebSocket*, const QJsonObject&)>;
    QHash<QString, WebHandler> m_webRoutes;

    void setupWSRoutes();
    bool addModelFromNetwork(const QString &modelName, const QJsonArray &modelData);

    QWebSocketServer *m_wsServer{nullptr};
    QList<QWebSocket*> m_sockets;

    explicit WebServerManager(QObject *parent = nullptr);
    ~WebServerManager() = default;
    Q_DISABLE_COPY(WebServerManager)
    QJsonObject getModelsInfo() const;
    QJsonArray getAllChannelsData();

public:
    void set_network(int mode,const QString& str);
    static WebServerManager& instance();
    void stop();
};
