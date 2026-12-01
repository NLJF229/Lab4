QT += widgets sql
QT += testlib
CONFIG += console c++17
CONFIG -= app_bundle

SOURCES += \
    uitest.cpp \
    ../loginview.cpp \
    ../masteview.cpp \
    ../dbmanager.cpp

HEADERS += \
    ../loginview.h \
    ../masteview.h \
    ../dbmanager.h \
    ../appconfig.h

FORMS += \
    ../loginview.ui \
    ../masteview.ui

TARGET = uitest
