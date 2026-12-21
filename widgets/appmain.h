#pragma once
#include <QWidget>
//#include <QGraphicsView>
//#include <QGraphicsProxyWidget>

// --- channel ---
class UartChannelManager;
class UartServerManager;
class CanServerManager;
class WebServerManager;
// --- UI page ---
class mincard;
class duochsetpage;
class desetpage;
class remotepage;
namespace Ui {class Mainwindow;}
class Mainwindow : public QWidget
{
    Q_OBJECT

protected:
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    bool event(QEvent *event) override;

private:
    QPoint m_startPos;
    int m_cardmode{0};
    bool m_isSwipeEd{false};
    void swipeLeft();
    void swipeRight();
    void swipeUp();
    void swipeDown();

    bool m_isPinchEd{false};
    void pinchEnlarge();
    void pinchreduce();

    Ui::Mainwindow *ui{nullptr};
    /*QGraphicsScene* scene{nullptr};
    QGraphicsView* view{nullptr};*/ /* UI rotate */
    std::array<mincard*, 37> m_chcards{}; // 0 Not Used
    duochsetpage* m_duoChSetPg{nullptr};
    desetpage* m_deSetPage{nullptr};
    remotepage* m_remotePg{nullptr};

    std::vector<UartChannelManager*> channels;
    std::vector<QThread*> m_chThreads;
    UartServerManager* uartServer{nullptr};
    CanServerManager* canServer{nullptr};
    WebServerManager* webServer{nullptr};
    QThread* m_serThread{nullptr};
    void initServer();

public:
    explicit Mainwindow(QWidget *parent = nullptr);
    ~Mainwindow();
    bool hasChCard(int ch) const;
};
