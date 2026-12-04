QT       += core gui sql

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++11

TARGET = shiyan3
TEMPLATE = app

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    main.cpp \
    database.cpp \
    mainwindow.cpp \
    loginpage.cpp \
    registerdialog.cpp \
    welcomepage.cpp \
    sexdelegate.cpp \
    patienteditdialog.cpp \
    patientpage.cpp \
    departmentpage.cpp \
    doctoreditdialog.cpp \
    doctorpage.cpp \
    historypage.cpp

HEADERS += \
    database.h \
    dbconfig.h \
    studentinfo.h \
    mainwindow.h \
    loginpage.h \
    registerdialog.h \
    welcomepage.h \
    sexdelegate.h \
    patienteditdialog.h \
    patientpage.h \
    departmentpage.h \
    doctoreditdialog.h \
    doctorpage.h \
    historypage.h

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
