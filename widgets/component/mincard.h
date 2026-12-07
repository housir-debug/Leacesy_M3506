#ifndef MINCARD_H
#define MINCARD_H

#include <QFrame>

namespace Ui {
class mincard;
}

class mincard : public QFrame
{
    Q_OBJECT

public:
    explicit mincard(QWidget *parent = nullptr);
    ~mincard();

private:
    Ui::mincard *ui;
};

#endif // MINCARD_H
