#include "auxiliary/global_static.h"
#include "auxiliary/signal_bus.h"
#include "ui_remotepage.h"
#include "remotepage.h"
#include <QGraphicsOpacityEffect>

remotepage::remotepage(QWidget *parent) : QWidget(parent),
    ui(new Ui::remotepage)
{
    QGraphicsOpacityEffect *logoOpacity = new QGraphicsOpacityEffect(this);
    logoOpacity->setOpacity(0.36);
    ui->setupUi(this);

    ui->label_logo->setGraphicsEffect(logoOpacity);
    hide();

    QObject::connect(&ChannelBus::instance(),&ChannelBus::switchRemote,this,[this](int reface){
        if (ConfigManager::control_Mode.load() != reface){
            ConfigManager::control_Mode.store(reface);
            if (reface == InterSt::LOCAL){
                hide();
            }else{
                show();
        }}},Qt::QueuedConnection);
}
remotepage::~remotepage()
{
    delete ui;
}
