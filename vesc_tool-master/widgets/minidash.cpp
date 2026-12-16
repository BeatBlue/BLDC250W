#include "minidash.h"
#include <QVBoxLayout>
#include <QIcon>

MiniDash::MiniDash(VescInterface *vesc, QWidget *parent)
    : QWidget(parent)
{
    setWindowTitle("ESC Monitor");
    setWindowIcon(QIcon(":/res/icons/icon.png"));
    resize(1200, 720);
    setMinimumSize(960, 600);

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    m_dashPage = new DashPage(vesc, this);
    layout->addWidget(m_dashPage);
}

MiniDash::~MiniDash()
{
}
