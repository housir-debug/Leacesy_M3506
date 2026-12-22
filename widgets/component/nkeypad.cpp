#include "auxiliary/global_static.h"
#include "ui_nkeypad.h"
#include "nkeypad.h"
#include <QTimer>

void nkeypad::on_btn0_clicked(){insertText("0");}
void nkeypad::on_btn1_clicked(){insertText("1");}
void nkeypad::on_btn2_clicked(){insertText("2");}
void nkeypad::on_btn3_clicked(){insertText("3");}
void nkeypad::on_btn4_clicked(){insertText("4");}
void nkeypad::on_btn5_clicked(){insertText("5");}
void nkeypad::on_btn6_clicked(){insertText("6");}
void nkeypad::on_btn7_clicked(){insertText("7");}
void nkeypad::on_btn8_clicked(){insertText("8");}
void nkeypad::on_btn9_clicked(){insertText("9");}
void nkeypad::on_btndot_clicked(){insertText(".");}
void nkeypad::on_btnenter_clicked(){insertText("↵");}
void nkeypad::insertText(const QString &text)
{
    QString current = ui->displayfield->text();

    if (text != "↵"){
        int pos = ui->displayfield->cursorPosition();
        if (pos < 0 || pos > current.length()) {pos = current.length();}

        current.insert(pos, text);
        ui->displayfield->setText(current);
        ui->displayfield->setCursorPosition(pos + 1);
    }else if (!current.isEmpty()){
        qCDebug(coNuKeP) << "Keyboard Input：" << current;
        emit valueEntered(current);
        ui->displayfield->clear();
    }
}
void nkeypad::on_deletebtn_clicked()
{
    QString current = ui->displayfield->text();

    if (!current.isEmpty()){
        int pos = ui->displayfield->cursorPosition();
        if (pos < 0 || pos > current.length()) {pos = current.length();}

        current.remove(pos - 1, 1);
        ui->displayfield->setText(current);
        ui->displayfield->setCursorPosition(pos - 1);
    }
}

nkeypad::nkeypad(QWidget *parent) : QFrame(parent),
    ui(new Ui::nkeypad)
{
    ui->setupUi(this);

    m_longPressTimer = new QTimer(this);
    m_longPressTimer->setSingleShot(true);
    m_longPressTimer->setInterval(960); // 960 ms

    connect(ui->deletebtn, &QPushButton::pressed, this, [this]() {
        m_longPressTriggered = false;
        m_longPressTimer->start();
        m_isPressed = true;
        }, Qt::DirectConnection);
    connect(ui->deletebtn, &QPushButton::released, this, [this]() {
        m_longPressTimer->stop();
        m_isPressed = false;
        }, Qt::DirectConnection);

    connect(m_longPressTimer, &QTimer::timeout, this, [this]{
        if (m_isPressed && !m_longPressTriggered) {
            m_longPressTriggered = true;
            ui->displayfield->clear();
        }}, Qt::DirectConnection);
}
nkeypad::~nkeypad()
{
    delete ui;
}

void nkeypad::setPlaceholderText(const QString &text){ui->displayfield->setPlaceholderText(text);}
void nkeypad::setValue(const QString &value){ui->displayfield->setText(value);}
QString nkeypad::getvalue() const{return ui->displayfield->text();}
