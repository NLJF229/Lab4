#include "welcomeview.h"

#include <QDebug>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

WelcomeView::WelcomeView(QWidget *parent)
    : QWidget(parent)
{
    setWindowTitle(QStringLiteral("欢迎"));
    qDebug() << "create WelcomeView";

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(40, 40, 40, 40);
    layout->setSpacing(16);

    auto *title = new QLabel(QStringLiteral("欢迎使用诊疗管理系统"), this);
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet(QStringLiteral("font-size: 24px; font-weight: bold;"));
    layout->addWidget(title);
    layout->addSpacing(30);

    auto *btDepartment = new QPushButton(QStringLiteral("科室管理"), this);
    auto *btDoctor = new QPushButton(QStringLiteral("医生管理"), this);
    auto *btPatient = new QPushButton(QStringLiteral("患者管理"), this);
    for (QPushButton *bt : {btDepartment, btDoctor, btPatient}) {
        bt->setMinimumHeight(46);
        bt->setMaximumWidth(280);
    }
    layout->addWidget(btDepartment, 0, Qt::AlignHCenter);
    layout->addWidget(btDoctor, 0, Qt::AlignHCenter);
    layout->addWidget(btPatient, 0, Qt::AlignHCenter);
    layout->addStretch(1);

    connect(btDepartment, &QPushButton::clicked, this, &WelcomeView::goDepartmentView);
    connect(btDoctor, &QPushButton::clicked, this, &WelcomeView::goDoctorView);
    connect(btPatient, &QPushButton::clicked, this, &WelcomeView::goPatientView);
}

WelcomeView::~WelcomeView()
{
    qDebug() << "destroy WelcomeView";
}
