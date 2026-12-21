#pragma once
#include <QWidget>

namespace Ui {class desetpage;}
class desetpage : public QWidget
{
    Q_OBJECT

protected:
    void hideEvent(QHideEvent *event) override;

private:
    int m_currentSetMode{0};
    Ui::desetpage *ui{nullptr};

private slots:
    void on_pushButton_canid_clicked();
    void on_pushButton_netinform_clicked();
    void on_pushButton_refresh_clicked();

    void on_comboBox_canbaud_currentIndexChanged(int index);
    void on_comboBox_rs232baud_currentIndexChanged(int index);
    void on_comboBox_netmode_currentIndexChanged(int index);
    void on_comboBox_netconfig_currentIndexChanged(int index);

public:
    explicit desetpage(QWidget *parent = nullptr);
    ~desetpage();
};
namespace deSetPage {
    enum setMode : int {
        IP           = 0x00,
        SM           = 0x01,
        Gate         = 0x02,
        CAN_id       = 0x03,
    };
    enum netMode : int {
        net_static   = 0x00,
        net_DHCP     = 0x01,
    };
}

