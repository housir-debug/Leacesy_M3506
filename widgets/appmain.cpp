#include "auxiliary/battery_model.h"
#include "auxiliary/global_static.h"
#include "auxiliary/signal_bus.h"
#include "channel/uart_protocol.h"
#include "channel/uart_channel.h"
#include "control/vxi11_server.h"
#include "control/web_server.h"
#include "control/can_server.h"
#include "control/r32_server.h"
#include "interaction/remotepage.h"
#include "interaction/desetpage.h"
#include "interaction/duochsetpage.h"
#include "ui_appmain.h"
#include "appmain.h"
#include <QElapsedTimer>
#include <QGestureEvent>
#include <QThread>
#include <QTimer>

void Mainwindow::mouseReleaseEvent(QMouseEvent *event)
{
    m_isSwipeEd= false;
    event->accept();
}
void Mainwindow::mousePressEvent(QMouseEvent *event)
{
    m_startPos = event->pos();
    m_isSwipeEd= false;
    event->accept();
}
void Mainwindow::mouseMoveEvent(QMouseEvent *event)
{
    if (!m_isSwipeEd && !m_isPinchEd){
        QPoint delta = event->pos() - m_startPos;

        if (delta.x() < -150) {swipeLeft();}
        else if (delta.x() > 150) {swipeRight();}
        else if (delta.y() < -90) {swipeUp();}
        else if (delta.y() > 90) {swipeDown();}
    }

    event->accept();
}
void Mainwindow::swipeLeft()
{
    m_isSwipeEd = true;

    m_cardmode += 1;
    if (m_cardmode > minCard::total){m_cardmode = 0;}
    for (int ch = 1; ch < static_cast<int>(m_chcards.size()); ++ch) {
        m_chcards[ch]->SwitchCardMode(m_cardmode);
    }
}
void Mainwindow::swipeRight()
{
    m_isSwipeEd = true;

    m_cardmode -= 1;
    if (m_cardmode < 0){m_cardmode = minCard::total;}
    for (int ch = 1; ch < static_cast<int>(m_chcards.size()); ++ch) {
        m_chcards[ch]->SwitchCardMode(m_cardmode);
    }
}
void Mainwindow::swipeUp()
{
    m_isSwipeEd = true;

    if (!m_remotePg->isVisible()){
        if (m_deSetPage->isVisible()){
            m_deSetPage->hide();
        }else if (!m_duoChSetPg->isVisible()){
            m_duoChSetPg->show();
        }
    }
}
void Mainwindow::swipeDown()
{
    m_isSwipeEd = true;

    if (!m_remotePg->isVisible()){
        if (m_duoChSetPg->isVisible()){
            m_duoChSetPg->hide();
        }else if (!m_deSetPage->isVisible()){
            m_deSetPage->show();
        }
    }
}

bool Mainwindow::event(QEvent *event)
{
    if (event->type() == QEvent::Gesture) {
       QGestureEvent *ge = static_cast<QGestureEvent*>(event);
       QPinchGesture *pinch = static_cast<QPinchGesture*>(ge->gesture(Qt::PinchGesture));

       if (pinch) {
           if (pinch->state() == Qt::GestureUpdated) {
              if (!m_isPinchEd){ // not write Up, otherwise update more than once
                  qreal sf = pinch->totalScaleFactor();

                  if (sf >= 1.8) {pinchEnlarge();}
                  else if (sf <= 0.6) {pinchreduce();}
              }// -> return
           }else{m_isPinchEd = false;}// other type Reset

           ge->accept(pinch); // otherwise, only have Qt::GestureStarted
           return true;
       }
    }

    return QWidget::event(event); // not is gesture
}
void Mainwindow::pinchEnlarge()
{
    ConfigManager::control_Mode.store(InterSt::LOCAL);
    m_isPinchEd = true;
    m_remotePg->show();
}
void Mainwindow::pinchreduce()
{
    ConfigManager::control_Mode.store(InterSt::LOCAL);
    m_isPinchEd = true;
    m_remotePg->hide();
}

Mainwindow::Mainwindow(QWidget *parent) : QWidget(parent),
    ui(new Ui::Mainwindow)
{
    QElapsedTimer timer;
    timer.start();

    ui->setupUi(this);
    grabGesture(Qt::PinchGesture);
    for (int ch = 1;ch <= JV6xxx::MAX_CHANAL_CNT;ch++){
        auto card = ui->mincardpage->findChild<mincard*>(QString("frame_%1").arg(ch, 2, 10, QChar('0')));
        card->setChannel(ch);
        m_chcards[ch] = card;
    }

    qCDebug(aPMain)<<"UI initaled: " << timer.elapsed() << "ms";
    if (Module::enable_DisPlay) {
        this->showFullScreen(); // linuxfb -> immediately show

        /* rotate */
        /*scene = new QGraphicsScene(this);
        view  = new QGraphicsView(scene);//,this - don`t display
        QGraphicsProxyWidget* proxy = scene->addWidget(this);
        proxy->setFocusPolicy(Qt::NoFocus);
        proxy->setRotation(0);

        view->viewport()->setAttribute(Qt::WA_AcceptTouchEvents, false);
        view->setViewportUpdateMode(QGraphicsView::MinimalViewportUpdate);
        view->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        view->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        view->setDragMode(QGraphicsView::NoDrag);
        view->setFrameShape(QFrame::NoFrame);
        //view.rotate(0);
        view->show();*/
    }

    qCDebug(aPMain)<<"UI showed: " << timer.elapsed() << "ms";
    m_duoChSetPg = new duochsetpage(this); // hide
    qCDebug(aPMain)<<"UI duochsetpaged: " << timer.elapsed() << "ms";
    m_deSetPage = new desetpage(this); // hide
    qCDebug(aPMain)<<"UI desetpageed: " << timer.elapsed() << "ms";
    m_remotePg = new remotepage(this); // hide
    qCDebug(aPMain)<<"UI remoteed: " << timer.elapsed() << "ms";

    if (Module::enable_UartCh){
        using toUartCmd = void (ChannelBus::*)(quint16 cmds, const QByteArray& param,bool isScpi);
        std::vector<toUartCmd> Bus_toUCh = {
            #define CHANNEL(n) static_cast<toUartCmd>(&ChannelBus::to_UartChannel##n),
            CHANNEL_COUNT
            #undef CHANNEL
        };
        using toUartReset = void (ChannelBus::*)();
        std::vector<toUartReset> Bus_toUChRe = {
            #define CHANNEL(n) static_cast<toUartReset>(&ChannelBus::to_UartChannel##n##Reset),
            CHANNEL_COUNT
            #undef CHANNEL
        };

        for (const auto& config : ChannelBus::instance().configs) {
            QThread* worker = nullptr;

            if (!m_chThreads.empty() && m_chThreads.last().channels.size() < JV6xxx::Thread_CHSUM) {
                worker = m_chThreads.last().thread;
            }else{
                worker = new QThread(this);
                worker->setObjectName(QString("UartChThread_%1").arg(m_chThreads.size()));
                m_chThreads.append(ThreadSlot{{},worker});
                worker->start();
            }

            auto channel = new UartChannelManager();
            channel->moveToThread(worker);

            /// [&] not with Qt::QueuedConnection , lambda value invaild
            QMetaObject::invokeMethod(channel, [channel, config](){channel->initUartchannel(config.channel, config.port, config.baudRate);}, Qt::QueuedConnection);
            QObject::connect(&ChannelBus::instance(),Bus_toUChRe[config.channel-1],channel,&UartChannelManager::sendInitCommand,Qt::QueuedConnection);
            QObject::connect(&ChannelBus::instance(),Bus_toUCh[config.channel-1],channel,&UartChannelManager::writeFrame,Qt::QueuedConnection);

            auto card = m_chcards[config.channel];

            QObject::connect(channel,&UartChannelManager::CH_svChanged,card,&mincard::setSVersion,Qt::QueuedConnection);
            QObject::connect(channel,&UartChannelManager::CH_hvChanged,card,&mincard::setHVersion,Qt::QueuedConnection);
            QObject::connect(channel,&UartChannelManager::CH_VoltageChanged,card,&mincard::setDigitVoltage,Qt::QueuedConnection);
            QObject::connect(channel,&UartChannelManager::CH_CurrentAndUnitChanged,card,&mincard::setDigitCurrentAndUnit,Qt::QueuedConnection);
            QObject::connect(channel,&UartChannelManager::CH_isOutputChanged,card,&mincard::setDigitIsOutput,Qt::QueuedConnection);
            QObject::connect(channel,&UartChannelManager::CH_RangeChanged,card,&mincard::setRange,Qt::QueuedConnection);
            QObject::connect(channel,&UartChannelManager::CH_StatusChanged,card,&mincard::setStatus,Qt::QueuedConnection);
            QObject::connect(channel,&UartChannelManager::CH_cvChanged,card,&mincard::setDgstatusCv,Qt::QueuedConnection);
            QObject::connect(channel,&UartChannelManager::CH_ccChanged,card,&mincard::setDgstatusCc,Qt::QueuedConnection);
            QObject::connect(channel,&UartChannelManager::CH_ovpChanged,card,&mincard::setDgstatusOvp,Qt::QueuedConnection);
            QObject::connect(channel,&UartChannelManager::CH_impChanged,card,&mincard::setBatteryImp,Qt::QueuedConnection);
            QObject::connect(channel,&UartChannelManager::CH_DVMDCChanged,card,&mincard::setDVMVoltage,Qt::QueuedConnection);

            m_chThreads.last().channels.append(channel);
        }
    }

    m_serThread = new QThread(this);
    qCDebug(aPMain)<<"Channel Created &UI Changed: " << timer.elapsed() << "ms";
    QObject::connect(m_serThread, &QThread::started, this,[](){
        if (Module::enable_UartSer){
            QObject::connect(&ChannelBus::instance(),&ChannelBus::set_RS232Baud,&UartServerManager::instance(),&UartServerManager::changeBaudRate,Qt::QueuedConnection);
        }
        if (Module::enable_CanSer){
            QObject::connect(&ChannelBus::instance(),&ChannelBus::set_canbaud,&CanServerManager::instance(),&CanServerManager::changeBaudRate,Qt::QueuedConnection);
            QObject::connect(&ChannelBus::instance(),&ChannelBus::to_CanServer,&CanServerManager::instance(),&CanServerManager::sendFrame,Qt::QueuedConnection);
        }
        if (Module::enable_WebSer){
            QObject::connect(&ChannelBus::instance(),&ChannelBus::set_network,&WebServerManager::instance(),&WebServerManager::set_network,Qt::QueuedConnection);
        }
        if (Module::enable_VxiSer){
            vxi11_server::instance();
        }}, Qt::DirectConnection);
    QObject::connect(m_serThread, &QThread::finished, this, [](){
        if (Module::enable_UartSer) { UartServerManager::instance().stop(); }
        if (Module::enable_CanSer)  { CanServerManager::instance().stop(); }
        if (Module::enable_WebSer)  { WebServerManager::instance().stop(); }
        if (Module::enable_VxiSer)  { vxi11_server::instance().stop(); }
        }, Qt::DirectConnection);

    m_serThread->start();
    m_serThread->setObjectName("ServerThread");
    qCDebug(aPMain)<<"Server Created: " << timer.elapsed() << "ms";
}
Mainwindow::~Mainwindow()
{
    // stop m_serThread -> finished signed
    if (m_serThread && m_serThread->isRunning()) {
        m_serThread->quit();
        m_serThread->wait(3000);
    }//inherit this -> auto delete

    for (auto &slot : m_chThreads) {
        for (UartChannelManager *ch : qAsConst(slot.channels)) {
            QMetaObject::invokeMethod(ch, [ch]{ ch->deleteLater(); }, Qt::QueuedConnection);
        }

        if (slot.thread && slot.thread->isRunning()) {
            slot.thread->quit();
            slot.thread->wait(3000);
        }

        slot.channels.clear();
    }

    //delete view;
    delete ui;
}
