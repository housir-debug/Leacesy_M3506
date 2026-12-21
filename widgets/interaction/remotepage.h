#pragma once
#include <QWidget>

namespace Ui {class remotepage;}
class remotepage : public QWidget
{
    Q_OBJECT

public:
    explicit remotepage(QWidget *parent = nullptr);
    ~remotepage();

private:
    Ui::remotepage *ui{nullptr};
};
