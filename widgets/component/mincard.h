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
    void setChannel(int ch);
    quint8 m_Channel{0};
    /* digital */
    void setDigitIsOutput(bool state);
    bool getDigitIsOutput();
    void setDigitVoltage(float value);
    float m_DigitVoltage{0.0f};
    void setDigitCurrentAndUnit(float value);
    QString getDigitCuUnit() const;
    float m_DigitCurrent{0.0f};
    quint8 m_DigitRange{0};
    void setDigitChCv(bool state);
    bool getDigitChCv();
    void setDigitChCc(bool state);
    bool getDigitChCc();
    void setDigitChOvp(bool state);
    bool getDigitChOvp();
    /* battery */
    bool m_BatteryCharge{false};
    void setBatterySOC(float value);
    float m_BatterySOC{0.0f};
    /* dvm */
    void setDVMVoltage(float value);
    float m_DVMVoltage{0.0f};
    /* version */
    void setSVersion(const QString &ver);
    QString getSVersion() const;
    void setHVersion(const QString &ver);
    QString getHVersion() const;
    /* status */
    void setStatus(const QString &status);
    QString m_ChStatus{""};
    /* dgstatus */
    void setDgstatusCv(float value);
    float m_DgstatusCv{0.0f};
    void setDgstatusCc(float value);
    float m_DgstatusCc{0.0f};
    void setDgstatusOvp(float value);
    float m_DgstatusOvp{0.0f};
};
namespace minCard {
    enum pageMode : int {
        Digital      = 0x00,
        Battery      = 0x01,
        DVM          = 0x02,
        Version      = 0x03,
        Status       = 0x04,
        DgStatus     = 0x05,
        total        = 0x05,//
        Select       = 0x06,
    };
}
