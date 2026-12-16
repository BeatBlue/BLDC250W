/*
    ESC Monitor - Realtime Telemetry & Efficiency Monitor
    Authors: Nguyễn Thành Đô - 22722501, Lê Thành Được - 22726351
    Based on VESC Tool Core Engine
*/

#include "widgets/minidash.h"
#include "vescinterface.h"
#include "utility.h"

#include <QApplication>
#include <QStyleFactory>
#include <QPalette>
#include <QPixmapCache>
#include <QFontDatabase>
#include <QTimer>
#include <QDir>

static void addFonts()
{
    QFontDatabase::addApplicationFont("://res/fonts/Roboto/Roboto-Regular.ttf");
    QFontDatabase::addApplicationFont("://res/fonts/Roboto/Roboto-Bold.ttf");
    QFontDatabase::addApplicationFont("://res/fonts/Roboto/Roboto-Medium.ttf");
    QFontDatabase::addApplicationFont("://res/fonts/Roboto_Mono/RobotoMono-Regular.ttf");
    QFontDatabase::addApplicationFont("://res/fonts/Roboto_Mono/RobotoMono-Bold.ttf");
}

int main(int argc, char *argv[])
{
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QCoreApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);
#endif

    QApplication app(argc, argv);

    QCoreApplication::setOrganizationName("DoAn");
    QCoreApplication::setOrganizationDomain("DoAn.com");
    QCoreApplication::setApplicationName("ESC Monitor");

    addFonts();

    // Dark cyber-industrial palette
    app.setStyle(QStyleFactory::create("Fusion"));
    QPalette darkPalette;
    darkPalette.setColor(QPalette::Window, QColor(10, 14, 20));
    darkPalette.setColor(QPalette::WindowText, QColor(220, 220, 220));
    darkPalette.setColor(QPalette::Disabled, QPalette::WindowText, QColor(100, 115, 130));
    darkPalette.setColor(QPalette::Base, QColor(14, 20, 28));
    darkPalette.setColor(QPalette::AlternateBase, QColor(20, 28, 38));
    darkPalette.setColor(QPalette::ToolTipBase, QColor(25, 35, 45));
    darkPalette.setColor(QPalette::ToolTipText, QColor(220, 220, 220));
    darkPalette.setColor(QPalette::Text, QColor(220, 220, 220));
    darkPalette.setColor(QPalette::Disabled, QPalette::Text, QColor(100, 115, 130));
    darkPalette.setColor(QPalette::Button, QColor(14, 20, 28));
    darkPalette.setColor(QPalette::ButtonText, QColor(220, 220, 220));
    darkPalette.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(100, 115, 130));
    darkPalette.setColor(QPalette::BrightText, Qt::red);
    darkPalette.setColor(QPalette::Link, QColor(0, 229, 255));
    darkPalette.setColor(QPalette::Highlight, QColor(0, 229, 255));
    darkPalette.setColor(QPalette::HighlightedText, QColor(10, 14, 20));
    app.setPalette(darkPalette);

    QPixmapCache::setCacheLimit(256000);

    // Initialize VESC backend
    VescInterface *vesc = new VescInterface;
    vesc->fwConfig()->loadParamsXml(Utility::configPath("fw.xml"));
    Utility::configLoadLatest(vesc);

    // Create and display main ESC Monitor dashboard
    MiniDash *dash = new MiniDash(vesc);
    dash->show();

    // Automatic VESC hardware connection
    QTimer::singleShot(600, vesc, [vesc]() {
        vesc->autoconnect();
    });

    int res = app.exec();

    delete dash;
    delete vesc;

    return res;
}
