QT += core gui network widgets

TEMPLATE = app
TARGET = shiyan4
CONFIG += c++11

DEFINES += QT_DEPRECATED_WARNINGS

win32-g++ {
    QMAKE_CXXFLAGS += -finput-charset=UTF-8 -fexec-charset=UTF-8
}

INCLUDEPATH += .

SOURCES += \
    main.cpp \
    core/protocol.cpp \
    core/devicestate.cpp \
    core/devicemanager.cpp \
    net/session.cpp \
    net/tcpserver.cpp \
    model/devicetablemodel.cpp \
    ui/devicecard.cpp \
    ui/mainwindow.cpp

HEADERS += \
    core/protocol.h \
    core/devicestate.h \
    core/devicemanager.h \
    net/session.h \
    net/tcpserver.h \
    model/devicetablemodel.h \
    ui/devicecard.h \
    ui/mainwindow.h
