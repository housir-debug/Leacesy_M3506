#include "auxiliary/global_static.h"
#include "auxiliary/signal_bus.h"
#include "ui_desetpage.h"
#include "desetpage.h"

void desetpage::hideEvent(QHideEvent *event)
{
    ui->frame_key->hide();
    QWidget::hideEvent(event);
}

void desetpage::on_pushButton_canid_clicked()
{
    if (!ui->frame_key->isVisible()){
        ui->frame_key->show();
    }else{
        ui->frame_key->hide();
    }

    m_currentSetMode = deSetPage::CAN_id;
}
void desetpage::on_pushButton_netinform_clicked()
{
    if (!ui->frame_key->isVisible()){
        ui->frame_key->show();
    }else{
        ui->frame_key->hide();
    }

    switch (m_currentSetMode) { // to -> set
    case deSetPage::IP:
        ui->frame_key->setPlaceholderText(ConfigManager::IP);
        break;
    case deSetPage::SM:
         ui->frame_key->setPlaceholderText(ConfigManager::SM);
        break;
    case deSetPage::Gate:
         ui->frame_key->setPlaceholderText(ConfigManager::Gate);
        break;
    }
}
void desetpage::on_pushButton_refresh_clicked()
{
    ConfigManager::getNetworkConfig();

    if (ConfigManager::isDHCP){
        ui->comboBox_netmode->setCurrentIndex(deSetPage::net_DHCP);
        if (!ui->pushButton_refresh->isVisible()){
            ui->pushButton_refresh->show();
        }
    }else{
        ui->comboBox_netmode->setCurrentIndex(deSetPage::net_static);
        if (ui->pushButton_refresh->isVisible()){
            ui->pushButton_refresh->hide();
        }
    }

    switch (ui->comboBox_netconfig->currentIndex()) {
    case deSetPage::IP:
        ui->pushButton_netinform->setText(ConfigManager::IP);
        break;
    case deSetPage::SM:
        ui->pushButton_netinform->setText(ConfigManager::SM);
        break;
    case deSetPage::Gate:
        ui->pushButton_netinform->setText(ConfigManager::Gate);
        break;
    }
}

void desetpage::on_comboBox_canbaud_currentIndexChanged(int index)
{
    ConfigManager::s_canBaudIndex = index;
    emit ChannelBus::instance().set_canbaud();
}
void desetpage::on_comboBox_rs232baud_currentIndexChanged(int index)
{
    ConfigManager::s_rs232BaudIndex = index;
    emit ChannelBus::instance().set_RS232Baud();
}
void desetpage::on_comboBox_netmode_currentIndexChanged(int index)
{
    if (index == deSetPage::net_DHCP){
        emit ChannelBus::instance().set_network(NetMode::DHCP,"");
        ui->pushButton_refresh->show();
    }else{
        ui->pushButton_refresh->hide();
    }
}
void desetpage::on_comboBox_netconfig_currentIndexChanged(int index)
{
    m_currentSetMode = index;

    switch (index) {
    case deSetPage::IP:
        ui->pushButton_netinform->setText(ConfigManager::IP);
        break;
    case deSetPage::SM:
        ui->pushButton_netinform->setText(ConfigManager::SM);
        break;
    case deSetPage::Gate:
        ui->pushButton_netinform->setText(ConfigManager::Gate);
        break;
    }
}

desetpage::desetpage(QWidget *parent) : QWidget(parent),
    ui(new Ui::desetpage)
{
    ui->setupUi(this);

    ui->label_svalue->setText(Device::SoftVer);
    ui->label_hvalue->setText(Device::HardVer);
    ui->label_macvaluet->setText(ConfigManager::MAC);

    //ui->pushButton_refresh->hide();
    ui->pushButton_netinform->setText(ConfigManager::IP);
    ui->pushButton_canid->setText(QString("CAN-ID: %1").arg(ConfigManager::s_CANid));

    QSizePolicy selectsp = ui->frame_key->sizePolicy();
    selectsp.setRetainSizeWhenHidden(true);
    ui->frame_key->setSizePolicy(selectsp);
    ui->frame_key->hide();

    QObject::connect(&ChannelBus::instance(),&ChannelBus::interAcUpdate,this,[this](int mode){
        switch (mode) {
        case InterSt::CAN:
            ui->pushButton_canid->setText(QString("CAN-ID: %1").arg(ConfigManager::s_CANid.load()));
            ui->comboBox_canbaud->setCurrentIndex(ConfigManager::s_canBaudIndex);
            break;
        case InterSt::RS232:
            ui->comboBox_rs232baud->setCurrentIndex(ConfigManager::s_rs232BaudIndex);
            break;
        case InterSt::LAN_WEB:
            on_pushButton_refresh_clicked();
            break;
        default:
            qCCritical(inDeSeP)<<"(responseUpdate)Unexpected mode: "<<mode;
            break;
        }},Qt::QueuedConnection);

    QObject::connect(ui->frame_key,&nkeypad::valueEntered,this,[this](const QString &value){
        if (!value.isEmpty()){
            switch (m_currentSetMode) {
            case deSetPage::IP:
                emit ChannelBus::instance().set_network(NetMode::IP,value);
                break;
            case deSetPage::SM:
                emit ChannelBus::instance().set_network(NetMode::MASK,value);
                break;
            case deSetPage::Gate:
                emit ChannelBus::instance().set_network(NetMode::GATE,value);
                break;
            case deSetPage::CAN_id:
                if (ConfigManager::saveNewValue(ConfAddress::CanId,value.toUInt())){
                    ConfigManager::s_CANid = value.toUInt();
                    ui->pushButton_canid->setText(QString("CAN-ID: %1").arg(ConfigManager::s_CANid));
                }
                return;
            default:return;
            }}},Qt::DirectConnection);

    hide();
}
desetpage::~desetpage()
{
    delete ui;
}
