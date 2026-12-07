#ifndef CHSELECTPAGE_H
#define CHSELECTPAGE_H

#include <QWidget>

namespace Ui {
class chselectpage;
}

class chselectpage : public QWidget
{
    Q_OBJECT

public:
    explicit chselectpage(QWidget *parent = nullptr);
    ~chselectpage();

private:
    Ui::chselectpage *ui;
};

#endif // CHSELECTPAGE_H
