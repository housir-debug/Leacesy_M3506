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

        if (delta.x() < -300) {swipeLeft();}
        else if (delta.x() > 300) {swipeRight();}
        else if (delta.y() < -180) {swipeUp();}
        else if (delta.y() > 180) {swipeDown();}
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

void Mainwindow::initServer()
{
    if (Module::enable_UartCh){
        using ChannelBus_toUartCh = void (ChannelBus::*)(quint16 cmds, const QByteArray& param,bool isScpi);
        std::vector<ChannelBus_toUartCh> Bus_toUCh =
        {
            #define CHANNEL(n) static_cast<ChannelBus_toUartCh>(&ChannelBus::to_UartChannel##n),
            CHANNEL_COUNT
            #undef CHANNEL
        };
        using ChannelBus_toUartChReset = void (ChannelBus::*)();
        std::vector<ChannelBus_toUartChReset> Bus_toUChRe =
        {
            #define CHANNEL(n) static_cast<ChannelBus_toUartChReset>(&ChannelBus::to_UartChannel##n##Reset),
            CHANNEL_COUNT
            #undef CHANNEL
        };

        QHash<QThread*, int> threadLoad;
        for (const auto& config : ChannelBus::instance().configs) {
            QThread* worker = nullptr;

            if (!m_chThreads.empty()) {
                QThread* latest = m_chThreads.back();
                if (threadLoad.value(latest, 0) < JV6xxx::Thread_CHSUM) {
                    worker = latest;
                }
            }

            if (!worker){
                worker = new QThread(this);
                worker->setObjectName(QString("UartChThread_%1").arg(m_chThreads.size()));
                worker->start();

                threadLoad.insert(worker, 0);
                m_chThreads.push_back(worker);
            }

            auto channel = new UartChannelManager();
            channel->moveToThread(worker);

            QMetaObject::invokeMethod(channel, [channel,config](){
                channel->initUartchannel(config.channel, config.port, config.baudRate);
                }, Qt::QueuedConnection);
            QObject::connect(&ChannelBus::instance(),Bus_toUCh[config.channel-1],channel,&UartChannelManager::writeFrame,Qt::QueuedConnection);
            QObject::connect(&ChannelBus::instance(),Bus_toUChRe[config.channel-1],channel,&UartChannelManager::sendInitCommand,Qt::QueuedConnection);

            threadLoad[worker] += 1;
            channels.push_back(channel);
        }
    }

    m_serThread = new QThread(this);
    QObject::connect(m_serThread, &QThread::started, this,[this](){
        if (Module::enable_UartSer){
            uartServer = new UartServerManager();
            QObject::connect(&ChannelBus::instance(),&ChannelBus::set_RS232Baud,uartServer,&UartServerManager::changeBaudRate,Qt::QueuedConnection);
        }

        if (Module::enable_CanSer){
            canServer = new CanServerManager();
            QObject::connect(&ChannelBus::instance(),&ChannelBus::set_canbaud,canServer,&CanServerManager::changebaud,Qt::QueuedConnection);
            QObject::connect(&ChannelBus::instance(),&ChannelBus::to_CanServer,canServer,&CanServerManager::sendFrame,Qt::QueuedConnection);
        }

        if (Module::enable_WebSer){
            webServer = new WebServerManager();
            //webServer->m_ChPage = m_ChPage;
            QObject::connect(&ChannelBus::instance(),&ChannelBus::set_network,webServer,&WebServerManager::set_network,Qt::QueuedConnection);
        }

        if (Module::enable_VxiSer){
            vxi11_server::instance();
        }}, Qt::DirectConnection);
    QObject::connect(m_serThread, &QThread::finished, this, [this](){
        if (Module::enable_UartSer) { delete uartServer; uartServer = nullptr; }
        if (Module::enable_CanSer)  { delete canServer;  canServer  = nullptr; }
        if (Module::enable_WebSer)  { delete webServer;  webServer  = nullptr; }
        if (Module::enable_VxiSer)  { vxi11_server::instance().stop(); }
        }, Qt::DirectConnection);

    m_serThread->setObjectName("ServerThread");
    m_serThread->start();
}

Mainwindow::Mainwindow(QWidget *parent) : QWidget(parent),
    ui(new Ui::Mainwindow)
{
    QElapsedTimer timer;
    timer.start();

    ui->setupUi(this);
    grabGesture(Qt::PinchGesture);
    qCDebug(aPMain)<<"UI setup: " << timer.elapsed() << "ms";

    for (int ch = 1; ch <= JV6xxx::MAX_CHANAL_CNT; ++ch) {
        mincard *card = ui->mincardpage->findChild<mincard*>(QString("frame_%1").arg(ch, 2, 10, QChar('0')));
        card->setChannel(ch);
        m_chcards[ch] = card;
    }
    if (Module::enable_DisPlay) {
        this->showFullScreen();
        // this->show();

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

    qCDebug(aPMain)<<"UI show: " << timer.elapsed() << "ms";
    //QTimer::singleShot(0, this, [this]{ // 0 ms
        QObject::connect(&ChannelBus::instance(),&ChannelBus::CH_isOutputChanged,this,[this](int ch, bool status){
            if (hasChCard(ch)){m_chcards[ch]->setDigitIsOutput(status);}
            },Qt::QueuedConnection);
        QObject::connect(&ChannelBus::instance(),&ChannelBus::CH_VoltageChanged,this,[this](int ch,float voltage){
            if (hasChCard(ch)){m_chcards[ch]->setDigitVoltage(voltage);}
            },Qt::QueuedConnection);
        QObject::connect(&ChannelBus::instance(),&ChannelBus::CH_CurrentAndUnitChanged,this,[this](int ch,float current){
            if (hasChCard(ch)){m_chcards[ch]->setDigitCurrentAndUnit(current);}
            },Qt::QueuedConnection);
        QObject::connect(&ChannelBus::instance(),&ChannelBus::CH_RangeChanged,this,[this](int ch,quint8 range){
            if (hasChCard(ch)){m_chcards[ch]->m_DigitRange = range;}
            },Qt::QueuedConnection);
        QObject::connect(&ChannelBus::instance(),&ChannelBus::CH_StatusChanged,this,[this](int ch,quint16 status){
            if (hasChCard(ch)){m_chcards[ch]->setStatus(QString("%1").arg(status, 16, 2, QLatin1Char('0')));}
            },Qt::QueuedConnection);
        QObject::connect(&ChannelBus::instance(),&ChannelBus::CH_cvChanged,this,[this](int ch,float cv){
            if (hasChCard(ch)){m_chcards[ch]->setDgstatusCv(cv);}
            },Qt::QueuedConnection);
        QObject::connect(&ChannelBus::instance(),&ChannelBus::CH_ccChanged,this,[this](int ch,float cc){
            if (hasChCard(ch)){m_chcards[ch]->setDgstatusCc(cc);}
            },Qt::QueuedConnection);
        QObject::connect(&ChannelBus::instance(),&ChannelBus::CH_ovpChanged,this,[this](int ch,float ovp){
            if (hasChCard(ch)){m_chcards[ch]->setDgstatusOvp(ovp);}
            },Qt::QueuedConnection);
        /*QObject::connect(&ChannelBus::instance(),&ChannelBus::CH_impChanged,this,[this](int ch,float imp){
            if (hasChCard(ch)){ui->label_volt->setText(QString::number(imp, 'f', 4));}
        },Qt::QueuedConnection);*/

        QObject::connect(&ChannelBus::instance(),&ChannelBus::CH_svChanged,this,[this](int ch,const QString &ver){
            if (hasChCard(ch)){m_chcards[ch]->setSVersion(ver);}
            },Qt::QueuedConnection);
        QObject::connect(&ChannelBus::instance(),&ChannelBus::CH_hvChanged,this,[this](int ch,const QString &ver){
            if (hasChCard(ch)){m_chcards[ch]->setHVersion(ver);}
            },Qt::QueuedConnection);

        m_duoChSetPg = new duochsetpage(this);
        m_deSetPage = new desetpage(this);
        m_remotePg = new remotepage(this);
        initServer();
    //});
        qCDebug(aPMain)<<"UI all-show: " << timer.elapsed() << "ms";
}
Mainwindow::~Mainwindow()
{
    // stop m_serThread -> finished signed
    if (m_serThread && m_serThread->isRunning()) {
        m_serThread->quit();
        m_serThread->wait(3000);
    }//inherit this -> auto delete

    for (auto& t : m_chThreads) {
        if (t && t->isRunning()) {
            t->quit();
            t->wait(3000);
        }
    }//inherit this -> auto delete
    m_chThreads.clear();

    for (UartChannelManager* ch : channels) {
        delete ch;
    }//not inherit, mannel delete
    channels.clear();

    //delete view;
    delete ui;
}
bool Mainwindow::hasChCard(int ch) const
{
    return ch >= 1 && ch < static_cast<int>(m_chcards.size());
}
