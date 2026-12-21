#include "auxiliary/global_static.h"
#include "auxiliary/signal_bus.h"
#include "channel/uart_protocol.h"
#include "ui_duochsetpage.h"
#include "duochsetpage.h"
#include <QMouseEvent>
#include <QtEndian>

void duochsetpage::hideEvent(QHideEvent *event)
{
    ui->comboBox_switch->setCurrentIndex(duoChSetPage::swLabel);
    ui->comboBox_range->setCurrentIndex(duoChSetPage::rgLabel);
    ui->comboBox_config->setCurrentIndex(duoChSetPage::cfLabel);
    ui->frame_selectch->hide();
    m_chselectshow = false;
    ui->frame_key->hide();
    m_currentSetMode = 0;

    QWidget::hideEvent(event);
}
void duochsetpage::on_pushButton_alloff_clicked(){setAllChannelsChecked(false);}
void duochsetpage::on_pushButton_allon_clicked(){setAllChannelsChecked(true);}
void duochsetpage::setAllChannelsChecked(bool checked)
{
    for (int ch = 1; ch <= JV6xxx::MAX_CHANAL_CNT; ++ch) {
        m_chButtons[ch]->setChecked(checked);
    }
}

void duochsetpage::on_pushButton_chselect_clicked()
{
    m_chselectshow = !m_chselectshow;

    if (m_chselectshow) {
        ui->frame_selectch->show();
    }else{
        ui->frame_selectch->hide();
    }
}
void duochsetpage::on_comboBox_switch_currentIndexChanged(int index)
{
    if (index > duoChSetPage::swLabel){
        quint16 cmds = index == duoChSetPage::ON ? JV6xxx::OUTP_ON : JV6xxx::OUTP_OFF;

        for (int ch = 1; ch <= JV6xxx::MAX_CHANAL_CNT; ++ch) {
            if (m_chButtons[ch]->isChecked()){
                ChannelBus::instance().to_Channel(ch, cmds, "",false);
            }
        }
    }
}
void duochsetpage::on_comboBox_range_currentIndexChanged(int index)
{
    if (index > duoChSetPage::rgLabel){
        quint8 rg = 0;
        switch (index) {
            case duoChSetPage::A:rg = JV6xxx::Param::A;break;
            case duoChSetPage::mA:rg = JV6xxx::Param::mA;break;
            case duoChSetPage::AUTO:rg = JV6xxx::Param::Auto;break;
        }

        for (int ch = 1; ch <= JV6xxx::MAX_CHANAL_CNT; ++ch) {
            if (m_chButtons[ch]->isChecked()){
                ChannelBus::instance().to_Channel(ch,JV6xxx::CurrRANG,QByteArray(1,rg),false);
            }
        }
    }
}
void duochsetpage::on_comboBox_config_currentIndexChanged(int index)
{
    if (index > duoChSetPage::cfLabel){
        m_currentSetMode = index;
        ui->frame_key->show();
    }else{
        m_currentSetMode = duoChSetPage::cfLabel;
        ui->frame_key->hide();
    }
}

duochsetpage::duochsetpage(QWidget *parent) : QWidget(parent),
    ui(new Ui::duochsetpage)
{
    ui->setupUi(this);

    QSizePolicy selectsp = ui->frame_selectch->sizePolicy();
    selectsp.setRetainSizeWhenHidden(true);
    ui->frame_selectch->setSizePolicy(selectsp);
    ui->frame_selectch->hide();

    QSizePolicy setsp = ui->frame_key->sizePolicy();
    setsp.setRetainSizeWhenHidden(true);
    ui->frame_key->setSizePolicy(setsp);
    ui->frame_key->hide();

    QObject::connect(ui->frame_key,&nkeypad::valueEntered,this,[this](const QString &value){
        if (!value.isEmpty()){
            QByteArray data(4,0);
            float val = value.toFloat();
            qToBigEndian(val, reinterpret_cast<uint8_t*>(data.data()));

            switch (m_currentSetMode) {
            case duoChSetPage::CV:
                for (int ch = 1; ch <= JV6xxx::MAX_CHANAL_CNT; ++ch) {
                    if (m_chButtons[ch]->isChecked()){
                        ChannelBus::instance().to_Channel(ch,JV6xxx::UartCMD::VOLT,data,false);
                    }
                }
                break;
            case duoChSetPage::CC:
                for (int ch = 1; ch <= JV6xxx::MAX_CHANAL_CNT; ++ch) {
                    if (m_chButtons[ch]->isChecked()){
                        ChannelBus::instance().to_Channel(ch,JV6xxx::UartCMD::CURR,data,false);
                    }
                }
                break;
            case duoChSetPage::OVP:
                for (int ch = 1; ch <= JV6xxx::MAX_CHANAL_CNT; ++ch) {
                    if (m_chButtons[ch]->isChecked()){
                        ChannelBus::instance().to_Channel(ch,JV6xxx::UartCMD::OVP,data,false);
                    }
                }
                break;
        }}},Qt::DirectConnection);

    for (int ch = 1; ch <= JV6xxx::MAX_CHANAL_CNT; ++ch) {
        auto *btn = ui->frame_chlist->findChild<QPushButton*>(QString("pushButton%1").arg(ch, 2, 10, QChar('0')));
        m_chButtons[ch] = btn;
    }

    hide();
}
duochsetpage::~duochsetpage()
{
    delete ui;
}
