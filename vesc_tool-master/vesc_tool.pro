#-------------------------------------------------
#
# ESC Monitor - Realtime Telemetry & Efficiency Monitor
# Based on VESC Tool Core Engine
#
#-------------------------------------------------

TARGET = ESC_Monitor
TEMPLATE = app

VT_VERSION = 7.01
VT_INTRO_VERSION = 1
VT_CONFIG_VERSION = 4
VT_IS_TEST_VERSION = 1
VT_GIT_COMMIT = "master"

DEFINES += VT_VERSION=$$VT_VERSION
DEFINES += VT_INTRO_VERSION=$$VT_INTRO_VERSION
DEFINES += VT_CONFIG_VERSION=$$VT_CONFIG_VERSION
DEFINES += VT_IS_TEST_VERSION=$$VT_IS_TEST_VERSION
DEFINES += VT_GIT_COMMIT=$$VT_GIT_COMMIT

greaterThan(QT_MAJOR_VERSION, 5) {
    CONFIG += c++17
} else {
    CONFIG += c++11
}

CONFIG += resources_big

win32: {
    DEFINES += _USE_MATH_DEFINES
}

!win32-msvc*: {
    QMAKE_CXXFLAGS += -Wno-deprecated-copy
}

# Core Qt modules
QT += core gui widgets network quick quickcontrols2 quickwidgets svg gui-private
greaterThan(QT_MAJOR_VERSION, 5): QT += opengl openglwidgets
!ios: {
    QT += printsupport
    !android: {
        qtHaveModule(serialport) {
            DEFINES += HAS_SERIALPORT
            QT += serialport
        }
    }
}

qtHaveModule(bluetooth) {
    DEFINES += HAS_BLUETOOTH
    QT += bluetooth
}

CONFIG += exclude_fw

# Build directories
release_win {
    DESTDIR = build/win
    OBJECTS_DIR = build/win/obj
    MOC_DIR = build/win/obj
    RCC_DIR = build/win/obj
    UI_DIR = build/win/obj
}

SOURCES += main.cpp \
    bleuartdummy.cpp \
    packet.cpp \
    pollmanager.cpp \
    vbytearray.cpp \
    commands.cpp \
    configparams.cpp \
    configparam.cpp \
    vescinterface.cpp \
    digitalfiltering.cpp \
    utility.cpp \
    tcpserversimple.cpp \
    udpserversimple.cpp \
    tcphub.cpp \
    hexfile.cpp

HEADERS += \
    bleuartdummy.h \
    packet.h \
    pollmanager.h \
    vbytearray.h \
    commands.h \
    datatypes.h \
    configparams.h \
    configparam.h \
    vescinterface.h \
    digitalfiltering.h \
    utility.h \
    tcpserversimple.h \
    udpserversimple.h \
    tcphub.h \
    hexfile.h

contains(DEFINES, HAS_BLUETOOTH) {
    SOURCES += bleuart.cpp
    HEADERS += bleuart.h
}

# Sub-components
include(widgets/widgets.pri)
include(lzokay/lzokay.pri)
include(heatshrink/heatshrink.pri)
include(maddy/maddy.pri)

# Resources
RESOURCES += res.qrc
RESOURCES += res/config/res_config.qrc
RESOURCES += res_neutral.qrc

CONFIG -= warn_on
