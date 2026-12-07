#ifndef SINCHSETPAGE_H
#define SINCHSETPAGE_H

#include <QWidget>

namespace Ui {
class maxchpage;
}

class maxchpage : public QWidget
{
    Q_OBJECT

public:
    explicit maxchpage(QWidget *parent = nullptr);
    ~maxchpage();

private:
    Ui::maxchpage *ui;
};

#endif // SINCHSETPAGE_H
