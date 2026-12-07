#include "chselectpage.h"
#include "ui_chselectpage.h"

chselectpage::chselectpage(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::chselectpage)
{
    ui->setupUi(this);
}

chselectpage::~chselectpage()
{
    delete ui;
}
