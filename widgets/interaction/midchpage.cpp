#include "midchpage.h"
#include "ui_midchpage.h"

midchpage::midchpage(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::midchpage)
{
    ui->setupUi(this);
}

midchpage::~midchpage()
{
    delete ui;
}
