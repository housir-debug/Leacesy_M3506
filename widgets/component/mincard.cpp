#include "mincard.h"
#include "ui_mincard.h"

mincard::mincard(QWidget *parent) :
    QFrame(parent),
    ui(new Ui::mincard)
{
    ui->setupUi(this);
}

mincard::~mincard()
{
    delete ui;
}
