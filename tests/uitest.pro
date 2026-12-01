QT += widgets sql
QT += testlib
CONFIG += console c++17
CONFIG -= app_bundle
INCLUDEPATH += ..

SOURCES +=     uitest.cpp     ../dbmanager.cpp     ../idatabase.cpp     ../loginview.cpp     ../masteview.cpp     ../welcomeview.cpp     ../departmentview.cpp     ../doctorview.cpp     ../patientview.cpp     ../patienteditview.cpp

HEADERS +=     ../appconfig.h     ../dbmanager.h     ../idatabase.h     ../loginview.h     ../masteview.h     ../welcomeview.h     ../departmentview.h     ../doctorview.h     ../patientview.h     ../patienteditview.h

FORMS +=     ../loginview.ui     ../masteview.ui

RESOURCES +=     ../icons.qrc

TARGET = uitest
