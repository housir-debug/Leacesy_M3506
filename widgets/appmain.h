#pragma once
#include <QWidget>
#include <QElapsedTimer>
// --- channel ---
class UartChannelManager;
// --- control ---
class UartServerManager;
class CanServerManager;
class WebServerManager;
// --- UI page ---
class remoteoverlay;
class devicesetpage;
class channelsetting;
class channelpage;
// --- UI view ---
class QGraphicsScene;
class QGraphicsView;
namespace Ui {class Mainwindow;}
class Mainwindow : public QWidget
{
    Q_OBJECT
private:
    // --- channel ---
    std::vector<UartChannelManager*> channels;
    std::vector<QThread*> m_chThreads;
    // --- control ---
    UartServerManager* uartServer{nullptr};
    CanServerManager* canServer{nullptr};
    WebServerManager* webServer{nullptr};
    QThread* m_serThread{nullptr};
    // --- UI page ---
    remoteoverlay* m_RemoteOverlay{nullptr};
    devicesetpage* m_DeviceSetPage{nullptr};
    channelsetting* m_ChSetPage{nullptr};
    channelpage* m_ChPage{nullptr};
    Ui::Mainwindow *ui;
    // --- UI view ---
    //QGraphicsScene* scene{nullptr};
    //QGraphicsView* view{nullptr};

/*protected:
    bool event(QEvent *event) override;*/
private:
    QPoint m_touchPos;
    //QElapsedTimer m_touchTimer;
    bool m_touchPressed = false;
    //const int TOUCH_DEBOUNCE_MS = 40;

private slots:
    void on_pushButton_setting_clicked();
    void on_pushButton_remote_clicked();

public:
    explicit Mainwindow(QWidget *parent = nullptr);
    ~Mainwindow();

    void initUi();
    void testUi();
    void initO();
};
