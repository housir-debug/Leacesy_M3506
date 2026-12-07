#ifndef DUOCHSETPAGE_H
#define DUOCHSETPAGE_H

#include <QWidget>

namespace Ui {
class chsetpage;
}

class chsetpage : public QWidget
{
    Q_OBJECT

public:
    explicit chsetpage(QWidget *parent = nullptr);
    ~chsetpage();

private:
    Ui::chsetpage *ui;
};

#endif // DUOCHSETPAGE_H
