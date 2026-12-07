#include "minchpage.h"
#include "ui_chshowpage.h"

chshowpage::chshowpage(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::chshowpage)
{
    ui->setupUi(this);
}

chshowpage::~chshowpage()
{
    delete ui;
}
