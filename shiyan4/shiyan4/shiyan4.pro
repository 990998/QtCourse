QT += charts core gui network sql widgets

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
    core/scennerunner.cpp \
    core/alertmanager.cpp \
    core/csvutil.cpp \
    data/dataservice.cpp \
    net/session.cpp \
    net/tcpserver.cpp \
    model/devicetablemodel.cpp \
    ui/devicecard.cpp \
    ui/mainwindow.cpp \
    ui/scenepage.cpp \
    ui/sceneprogressdialog.cpp \
    ui/historypage.cpp

HEADERS += \
    core/protocol.h \
    core/devicestate.h \
    core/devicemanager.h \
    core/scenemodel.h \
    core/scennerunner.h \
    core/alertmanager.h \
    core/csvutil.h \
    data/dataservice.h \
    net/session.h \
    net/tcpserver.h \
    model/devicetablemodel.h \
    ui/devicecard.h \
    ui/mainwindow.h \
    ui/scenepage.h \
    ui/sceneprogressdialog.h \
    ui/historypage.h
