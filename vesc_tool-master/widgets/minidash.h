#ifndef MINIDASH_H
#define MINIDASH_H

#include <QWidget>
#include "vescinterface.h"
#include "dashpage.h"

class MiniDash : public QWidget
{
    Q_OBJECT
public:
    explicit MiniDash(VescInterface *vesc, QWidget *parent = nullptr);
    ~MiniDash();

private:
    DashPage *m_dashPage;
};

#endif // MINIDASH_H
