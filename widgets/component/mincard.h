#pragma once
#include <QFrame>

namespace Ui {class mincard;}
class mincard : public QFrame
{
    Q_OBJECT

protected:
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;

private:
    QTimer *m_holdTimer{nullptr};
    bool m_longPressed{false};
    bool m_isPressed{false};
    QPoint m_startPos{0,0};
    void mouseClickEd();

    void pressedStatus(bool state);
    bool getPressedStatus();
    Ui::mincard *ui{nullptr};

private slots:
    void on_comboBox_select_currentIndexChanged(int index);

public:
    explicit mincard(QWidget *parent = nullptr);
    ~mincard();
    QString toolTipText();

    void SwitchCardMode(int mode);
    void setChannel(quint8 ch);
    quint8 m_Channel{0};
    void setRange(quint8 rg);
    quint8 m_Range{0};

    /* digital */
    void setDigitIsOutput(bool state);
    void setDigitVoltage(float value);
    void setDigitCurrentAndUnit(float value);
    void setDigitChCv(bool state);
    void setDigitChCc(bool state);
    void setDigitChOvp(bool state);
    /* battery */
    bool m_BatteryCharge{false};
    void setBatterySOC(float value);
    void setBatteryImp(float value);
    /* dvm */
    void setDVMVoltage(float value);
    /* version */
    void setSVersion(const QString &ver);
    void setHVersion(const QString &ver);
    /* status */
    void setStatus(quint16 value);
    /* dgstatus */
    void setDgstatusCv(float value);
    void setDgstatusCc(float value);
    void setDgstatusOvp(float value);
};
namespace minCard {
    enum pageMode : int {
        Digital      = 0x00,
        Battery      = 0x01,
        DVM          = 0x02,
        Version      = 0x03,
        DgStatus     = 0x04,
        total        = 0x04,//
        Status       = 0x05,
        Select       = 0x06,
    };
}
