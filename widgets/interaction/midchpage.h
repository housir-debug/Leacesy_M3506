#ifndef MIDCHPAGE_H
#define MIDCHPAGE_H

#include <QWidget>

namespace Ui {
class midchpage;
}

class midchpage : public QWidget
{
    Q_OBJECT

public:
    explicit midchpage(QWidget *parent = nullptr);
    ~midchpage();

private:
    Ui::midchpage *ui;
};

#endif // MIDCHPAGE_H
