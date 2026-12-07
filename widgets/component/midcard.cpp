#include "midcard.h"
#include "ui_midcard.h"

midcard::midcard(QWidget *parent) :
    QFrame(parent),
    ui(new Ui::midcard)
{
    ui->setupUi(this);
}

midcard::~midcard()
{
    delete ui;
}
