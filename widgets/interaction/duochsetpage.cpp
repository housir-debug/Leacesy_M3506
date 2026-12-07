#include "duochsetpage.h"
#include "ui_chsetpage.h"

chsetpage::chsetpage(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::chsetpage)
{
    ui->setupUi(this);
}

chsetpage::~chsetpage()
{
    delete ui;
}
