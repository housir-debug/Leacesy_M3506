#ifndef MINCHPAGE_H
#define MINCHPAGE_H

#include <QWidget>

namespace Ui {
class chshowpage;
}

class chshowpage : public QWidget
{
    Q_OBJECT

public:
    explicit chshowpage(QWidget *parent = nullptr);
    ~chshowpage();

private:
    Ui::chshowpage *ui;
};

#endif // MINCHPAGE_H
