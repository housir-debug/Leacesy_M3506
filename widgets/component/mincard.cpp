#include "auxiliary/global_static.h"
#include "auxiliary/signal_bus.h"
#include "channel/uart_protocol.h"
#include "ui_mincard.h"
#include "mincard.h"
#include <QMouseEvent>
//#include <QToolTip>
#include <QTimer>
#include <QStyle>

void mincard::mouseReleaseEvent(QMouseEvent *event)
{
    if (m_isPressed && !m_longPressed){
        mouseClickEd();
    }

    m_isPressed = false;
    m_holdTimer->stop();
    pressedStatus(m_isPressed);

    QFrame::mouseReleaseEvent(event);

    if (ui->stackedWidget->currentIndex() == minCard::Select){
        ui->comboBox_select->showPopup();
    }
}
void mincard::mousePressEvent(QMouseEvent *event)
{
    m_isPressed = true;
    m_startPos = event->pos();
    pressedStatus(m_isPressed);

    m_longPressed = false;
    m_holdTimer->start();

    QFrame::mousePressEvent(event);
}
void mincard::mouseMoveEvent(QMouseEvent *event)
{
    if (m_isPressed && (event->pos() - m_startPos).manhattanLength() > 18){
        m_isPressed = false;
        m_holdTimer->stop();
        pressedStatus(m_isPressed);
    }

    QFrame::mouseMoveEvent(event);
}
void mincard::mouseClickEd()
{
    if (ui->stackedWidget->currentIndex() == minCard::Digital && m_Channel > 0) {
        qCDebug(aPMain) << "触发mincard点击：" << m_Channel;
        quint16 cmds = !getDigitIsOutput() ? JV6xxx::OUTP_ON : JV6xxx::OUTP_OFF;
        ChannelBus::instance().to_Channel(m_Channel, cmds, "",false);
    }
}

bool mincard::getPressedStatus(){return property("pressed").toBool();}
void mincard::pressedStatus(bool state)
{
    setProperty("pressed",state);
    style()->unpolish(this);
    style()->polish(this);
}
void mincard::on_comboBox_select_currentIndexChanged(int index){ui->stackedWidget->setCurrentIndex(index);}

mincard::mincard(QWidget *parent) : QFrame(parent),
    ui(new Ui::mincard)
{
    ui->setupUi(this);

    m_holdTimer = new QTimer(this);
    m_holdTimer->setSingleShot(true);
    m_holdTimer->setInterval(960);// ms

    connect(m_holdTimer, &QTimer::timeout, this, [this]{
        if (m_isPressed && !m_longPressed){
            //QToolTip::showText(mapToGlobal(rect().center()),toolTipText(), this, rect(), 36000); // 36s
            ui->stackedWidget->setCurrentIndex(minCard::Select);
            m_longPressed = true;
        }}, Qt::DirectConnection);
}
mincard::~mincard()
{
    delete ui;
}
QString mincard::toolTipText()
{
    return QString("CV: %1\nCC: %2\nOVP: %3")
            .arg(m_DgstatusCv)
            .arg(m_DgstatusCc)
            .arg(m_DgstatusOvp);
}

void mincard::SwitchCardMode(int mode)
{
    ui->comboBox_select->setCurrentIndex(mode);
    ui->stackedWidget->setCurrentIndex(mode);
} // inter auto ignore error value
void mincard::setChannel(int ch)
{
    m_Channel = ch; int ten = ch / 10; int one = ch % 10;
    ui->label_ch->setText(QString("-\n%1\n%2\n-").arg(ten).arg(one));
}
/* digital */
void mincard::setDigitIsOutput(bool state)
{
    ui->frame_digital->setProperty("outputed",state);
    ui->frame_digital->style()->unpolish(ui->frame_digital);
    ui->frame_digital->style()->polish(ui->frame_digital);
}
bool mincard::getDigitIsOutput(){return ui->frame_digital->property("outputed").toBool();}
void mincard::setDigitVoltage(float value)
{
    ui->label_volt->setText(QString::number(value, 'f', 4));
    m_DigitVoltage = value;
}
void mincard::setDigitCurrentAndUnit(float value)
{
    if ((qAbs(value) < 1e-4)){
        ui->label_currunit->setText(m_DigitRange == JV6xxx::Param::Auto ? "@\nmA" : "mA");
        ui->label_curr->setText(QString::number(value * 1000, 'f', 4));
    }else{
        ui->label_currunit->setText(m_DigitRange == JV6xxx::Param::Auto ? "@\nA" : "A");
        ui->label_curr->setText(QString::number(value, 'f', 4));
    }

    m_DigitCurrent = value;
}
QString mincard::getDigitCuUnit() const {return ui->label_currunit->text();}
void mincard::setDigitChCv(bool state)
{
    ui->frame_cv->setProperty("state",state);
    ui->frame_cv->style()->unpolish(ui->frame_cv);
    ui->frame_cv->style()->polish(ui->frame_cv);
}
bool mincard::getDigitChCv(){return ui->frame_cv->property("state").toBool();}
void mincard::setDigitChCc(bool state)
{
    ui->frame_cc->setProperty("state",state);
    ui->frame_cc->style()->unpolish(ui->frame_cc);
    ui->frame_cc->style()->polish(ui->frame_cc);
}
bool mincard::getDigitChCc(){return ui->frame_cc->property("state").toBool();}
void mincard::setDigitChOvp(bool state)
{
    ui->frame_ovp->setProperty("state",state);
    ui->frame_ovp->style()->unpolish(ui->frame_ovp);
    ui->frame_ovp->style()->polish(ui->frame_ovp);
}
bool mincard::getDigitChOvp(){return ui->frame_ovp->property("state").toBool();}
/* battery */
void mincard::setBatterySOC(float value)
{
    m_BatterySOC = value > 100.0f ? 100.0f : value < 0.0f ? 0.0f : value;
    ui->progressBar_batt->setValue(value); // only show int

    if (m_BatteryCharge){
        ui->progressBar_batt->setFormat("充电 - %p%");
    }else{
        ui->progressBar_batt->setFormat("放电 - %p%");
    }

    if (value >= 0.0f && value < 20.0f){
        ui->progressBar_batt->setProperty("status","low");
        ui->frame_batthat->setProperty("fulled",false);
    }else if(value >= 20.0f && value < 60.0f){
        ui->progressBar_batt->setProperty("status","mid");
        ui->frame_batthat->setProperty("fulled",false);
    }else if(value >= 60.0f && value < 100.0f){
        ui->progressBar_batt->setProperty("status","high");
        ui->frame_batthat->setProperty("fulled",false);
    }else if (value >= 100.0f){
        ui->progressBar_batt->setProperty("status","high");
        ui->frame_batthat->setProperty("fulled",true);
    }

    ui->progressBar_batt->style()->unpolish(ui->progressBar_batt);
    ui->progressBar_batt->style()->polish(ui->progressBar_batt);
    ui->frame_batthat->style()->unpolish(ui->frame_batthat);
    ui->frame_batthat->style()->polish(ui->frame_batthat);
}
/* dvm */
void mincard::setDVMVoltage(float value)
{
    ui->label_dvm->setText(QString::number(value, 'f', 4));
    m_DVMVoltage = value;
}
/* version */
void mincard::setSVersion(const QString &ver){ui->label_svalue->setText(ver);}
QString mincard::getSVersion() const {return ui->label_svalue->text();}
void mincard::setHVersion(const QString &ver){ui->label_hvalue->setText(ver);}
QString mincard::getHVersion() const {return ui->label_hvalue->text();}
/* status */
void mincard::setStatus(const QString &status)
{
    if (status.size() == 16){
        m_ChStatus = status;

        setDigitChCv(status.at(14) == QChar('1'));
        setDigitChCc(status.at(13) == QChar('1'));
        setDigitChOvp(status.at(11) == QChar('1'));

        if (ui->stackedWidget->currentIndex() == minCard::Status){
            for (int i = 0; i < 16; ++i) {
                QString btnName = QString("label_%1").arg(i+1);
                QLabel *btn = ui->statuschframe->findChild<QLabel*>(btnName);

                btn->setProperty("state", status.at(i) == "1");
                btn->style()->unpolish(btn);
                btn->style()->polish(btn);
            }
        }
    }
}
/* dgstatus */
void mincard::setDgstatusCv(float value)
{
    ui->label_cv->setText(QString::number(value, 'f', 3));
    m_DgstatusCv = value;
}
void mincard::setDgstatusCc(float value)
{
    ui->label_cc->setText(QString::number(value, 'f', 3));
    m_DgstatusCc = value;
}
void mincard::setDgstatusOvp(float value)
{
    ui->label_ovp->setText(QString::number(value, 'f', 3));
    m_DgstatusOvp = value;
}
