#ifndef REMOTEPAGE_H
#define REMOTEPAGE_H

#include <QWidget>

namespace Ui {
class remotepage;
}

class remotepage : public QWidget
{
    Q_OBJECT

public:
    explicit remotepage(QWidget *parent = nullptr);
    ~remotepage();

private:
    Ui::remotepage *ui;
};

#endif // REMOTEPAGE_H
