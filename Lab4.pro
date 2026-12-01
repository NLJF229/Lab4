QT += widgets sql

CONFIG += c++17

SOURCES += \
    dbmanager.cpp \
    idatabase.cpp \
    loginview.cpp \
    main.cpp \
    masteview.cpp \
    welcomeview.cpp \
    departmentview.cpp \
    doctorview.cpp \
    patientview.cpp \
    patienteditview.cpp

HEADERS += \
    appconfig.h \
    dbmanager.h \
    idatabase.h \
    loginview.h \
    masteview.h \
    welcomeview.h \
    departmentview.h \
    doctorview.h \
    patientview.h \
    patienteditview.h

FORMS += \
    loginview.ui \
    masteview.ui

RESOURCES += \
    icons.qrc

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
