#include "desetpage.h"
#include "ui_desetpage.h"

desetpage::desetpage(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::desetpage)
{
    ui->setupUi(this);
}

desetpage::~desetpage()
{
    delete ui;
}
