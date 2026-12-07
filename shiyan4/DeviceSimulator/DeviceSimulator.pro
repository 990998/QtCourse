QT += core gui network widgets

TEMPLATE = app
TARGET = DeviceSimulator
CONFIG += c++11

DEFINES += QT_DEPRECATED_WARNINGS

win32-g++ {
    QMAKE_CXXFLAGS += -finput-charset=UTF-8 -fexec-charset=UTF-8
}

INCLUDEPATH += .

SOURCES += \
    main.cpp \
    virtualdevice.cpp \
    simulatorwindow.cpp

HEADERS += \
    virtualdevice.h \
    simulatorwindow.h
