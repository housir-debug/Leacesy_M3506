#include "sinchsetpage.h"
#include "ui_maxchpage.h"

maxchpage::maxchpage(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::maxchpage)
{
    ui->setupUi(this);
}

maxchpage::~maxchpage()
{
    delete ui;
}
