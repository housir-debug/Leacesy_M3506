#pragma once
#include <QWidget>

class QPushButton;
namespace Ui {class duochsetpage;}
class duochsetpage : public QWidget
{
    Q_OBJECT

protected:
    void hideEvent(QHideEvent *event) override;

private:
    int m_currentSetMode{0};
    bool m_chselectshow{false};
    Ui::duochsetpage *ui{nullptr};
    std::array<QPushButton*, 37> m_chButtons{};

private slots:
    void on_pushButton_allon_clicked();
    void on_pushButton_alloff_clicked();
    void setAllChannelsChecked(bool checked);

    void on_pushButton_chselect_clicked();
    void on_comboBox_switch_currentIndexChanged(int index);
    void on_comboBox_range_currentIndexChanged(int index);
    void on_comboBox_config_currentIndexChanged(int index);

public:
    explicit duochsetpage(QWidget *parent = nullptr);
    ~duochsetpage();
};
namespace duoChSetPage {
    enum comboSwitch : int {
        swLabel      = 0x00,
        ON           = 0x01,
        OFF          = 0x02,
    };
    enum comboRange : int {
        rgLabel      = 0x00,
        A            = 0x01,
        mA           = 0x02,
        AUTO         = 0x03,
    };
    enum comboConfig : int {
        cfLabel      = 0x00,
        CV           = 0x01,
        CC           = 0x02,
        OVP          = 0x03,
        SOC          = 0x03,
    };
}
