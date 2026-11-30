QT += core sql
QT -= gui
CONFIG += console c++17
CONFIG -= app_bundle

SOURCES += \
    selftest.cpp \
    ../dbmanager.cpp

HEADERS += \
    ../dbmanager.h

TARGET = selftest
