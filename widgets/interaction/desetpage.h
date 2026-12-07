#ifndef DESETPAGE_H
#define DESETPAGE_H

#include <QWidget>

namespace Ui {
class desetpage;
}

class desetpage : public QWidget
{
    Q_OBJECT

public:
    explicit desetpage(QWidget *parent = nullptr);
    ~desetpage();

private:
    Ui::desetpage *ui;
};

#endif // DESETPAGE_H
