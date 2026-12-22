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
        quint16 cmds = !ui->frame_digital->property("outputed").toBool() ? JV6xxx::OUTP_ON : JV6xxx::OUTP_OFF;
        ChannelBus::instance().to_Channel(m_Channel, cmds, "",false);
        qCDebug(coMinCd) << "点击 mincard：" << m_Channel;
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
    return QString("CV: \nCC: \nOVP: ");
}

void mincard::SwitchCardMode(int mode)
{
    ui->comboBox_select->setCurrentIndex(mode);
    ui->stackedWidget->setCurrentIndex(mode);
} // inter auto ignore error value
void mincard::setChannel(quint8 ch)
{
    m_Channel = ch; int ten = ch / 10; int one = ch % 10;
    ui->label_ch->setText(QString("-\n%1\n%2\n-").arg(ten).arg(one));
}
void mincard::setRange(quint8 rg){m_Range = rg;}
/* digital */
void mincard::setDigitIsOutput(bool state)
{
    ui->frame_digital->setProperty("outputed",state);
    ui->frame_digital->style()->unpolish(ui->frame_digital);
    ui->frame_digital->style()->polish(ui->frame_digital);
    ChannelBus::instance().modifyChannel(m_Channel, [&](ChannelData &d){
        d.IsOutput = state;
    });
}
void mincard::setDigitVoltage(float value)
{
    ui->label_volt->setText(QString::number(value, 'f', 4));
    ChannelBus::instance().modifyChannel(m_Channel, [&](ChannelData &d){
        d.DigitVoltage = value;
    });
}
void mincard::setDigitCurrentAndUnit(float value)
{
    bool small = qAbs(value) < 1e-4f;
    const char *unit = small
        ? (m_Range == JV6xxx::Auto ? "@\nmA" : "mA")
        : (m_Range == JV6xxx::Auto ? "@\nA" : "A");
    float stored = small ? value * 1000.0f : value;

    ui->label_currunit->setText(QString::fromLatin1(unit));
    ui->label_curr->setText(QString::number(stored, 'f', 4));

    ChannelBus::instance().modifyChannel(m_Channel, [&](ChannelData &d){
        strncpy(d.DigitUnit, unit, sizeof(d.DigitUnit) - 1);
        d.DigitUnit[sizeof(d.DigitUnit) - 1] = '\0';
        d.DigitCurrent = stored;
    });
}
void mincard::setDigitChCv(bool state)
{
    ui->frame_cv->setProperty("state",state);
    ui->frame_cv->style()->unpolish(ui->frame_cv);
    ui->frame_cv->style()->polish(ui->frame_cv);
    ChannelBus::instance().modifyChannel(m_Channel, [&](ChannelData &d){
        d.DgstateCv = state;
    });
}
void mincard::setDigitChCc(bool state)
{
    ui->frame_cc->setProperty("state",state);
    ui->frame_cc->style()->unpolish(ui->frame_cc);
    ui->frame_cc->style()->polish(ui->frame_cc);
    ChannelBus::instance().modifyChannel(m_Channel, [&](ChannelData &d){
        d.DgstateCc = state;
    });
}
void mincard::setDigitChOvp(bool state)
{
    ui->frame_ovp->setProperty("state",state);
    ui->frame_ovp->style()->unpolish(ui->frame_ovp);
    ui->frame_ovp->style()->polish(ui->frame_ovp);
    ChannelBus::instance().modifyChannel(m_Channel, [&](ChannelData &d){
        d.DgstateOvp = state;
    });
}
/* battery */
void mincard::setBatterySOC(float value)
{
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

    ui->progressBar_batt->setValue(value); // only show int
    ChannelBus::instance().modifyChannel(m_Channel, [&](ChannelData &d){
        d.BatterySOC = value > 100.0f ? 100.0f : value < 0.0f ? 0.0f : value;
    });
}
void mincard::setBatteryImp(float value){Q_UNUSED(value);}
/* dvm */
void mincard::setDVMVoltage(float value)
{
    ui->label_dvm->setText(QString::number(value, 'f', 4));
    ChannelBus::instance().modifyChannel(m_Channel, [&](ChannelData &d){
        d.DVMVoltage = value;
    });
}
/* version */
void mincard::setSVersion(const QString &ver)
{
    ui->label_svalue->setText(ver);
    QByteArray utf8 = ver.toUtf8();
    ChannelBus::instance().modifyChannel(m_Channel, [&](ChannelData &d){
        strncpy(d.Sversion, utf8.constData(), sizeof(d.Sversion) - 1);
        d.Sversion[sizeof(d.Sversion) - 1] = '\0';
    });
}
void mincard::setHVersion(const QString &ver)
{
    ui->label_hvalue->setText(ver);
    QByteArray utf8 = ver.toUtf8();
    ChannelBus::instance().modifyChannel(m_Channel, [&](ChannelData &d){
        strncpy(d.Hversion, utf8.constData(), sizeof(d.Hversion) - 1);
        d.Hversion[sizeof(d.Hversion) - 1] = '\0';
    });
}
/* status */
void mincard::setStatus(quint16 value)
{
    QString status = QString("%1").arg(value, 16, 2, QLatin1Char('0'));

    if (status.size() == 16){
        QByteArray utf8 = status.toUtf8();
        ChannelBus::instance().modifyChannel(m_Channel, [&](ChannelData &d){
            strncpy(d.ChStatus, utf8.constData(), sizeof(d.ChStatus) - 1);
            d.ChStatus[sizeof(d.ChStatus) - 1] = '\0';
        });

        setDigitChCv(status.at(14) == QChar('1'));
        setDigitChCc(status.at(13) == QChar('1'));
        setDigitChOvp(status.at(11) == QChar('1'));

        if (ui->stackedWidget->currentIndex() == minCard::Status){
            for (int i = 0; i < 16; ++i) {
                QString btnName = QString("label_%1").arg(i+1, 2, 10, QChar('0'));
                QLabel *btn = ui->statuschframe->findChild<QLabel*>(btnName);

                btn->setProperty("state", status.at(i) == QChar('1'));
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
    ChannelBus::instance().modifyChannel(m_Channel, [&](ChannelData &d){
        d.DgstatusCv = value;
    });
}
void mincard::setDgstatusCc(float value)
{
    ui->label_cc->setText(QString::number(value, 'f', 3));
    ChannelBus::instance().modifyChannel(m_Channel, [&](ChannelData &d){
        d.DgstatusCc = value;
    });
}
void mincard::setDgstatusOvp(float value)
{
    ui->label_ovp->setText(QString::number(value, 'f', 3));
    ChannelBus::instance().modifyChannel(m_Channel, [&](ChannelData &d){
        d.DgstatusOvp = value;
    });
}
