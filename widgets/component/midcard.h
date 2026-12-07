#ifndef MIDCARD_H
#define MIDCARD_H

#include <QFrame>

namespace Ui {
class midcard;
}

class midcard : public QFrame
{
    Q_OBJECT

public:
    explicit midcard(QWidget *parent = nullptr);
    ~midcard();

private:
    Ui::midcard *ui;
};

#endif // MIDCARD_H
