#include "remotepage.h"
#include "ui_remotepage.h"

remotepage::remotepage(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::remotepage)
{
    ui->setupUi(this);
}

remotepage::~remotepage()
{
    delete ui;
}
