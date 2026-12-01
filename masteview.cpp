#include "masteview.h"
#include "ui_masteview.h"

#include "appconfig.h"
#include "dbmanager.h"
#include "idatabase.h"

#include "departmentview.h"
#include "doctorview.h"
#include "loginview.h"
#include "patienteditview.h"
#include "patientview.h"
#include "welcomeview.h"

#include <QDebug>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QStackedWidget>

MasteView::MasteView(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::MasteView)
{
    ui->setupUi(this);

    setWindowTitle(QStringLiteral("诊疗管理系统 - 实验三"));
    resize(920, 620);
    // 视频 part3c：去掉窗口边框（嵌入式触摸屏风格）
    setWindowFlags(Qt::FramelessWindowHint);

    QString dbError;
    if (!DbManager::instance().open(&dbError))
        QMessageBox::critical(this, QStringLiteral("数据库错误"), dbError);

    connect(ui->stackedWidget, &QStackedWidget::currentChanged,
            this, &MasteView::onStackedWidgetCurrentChanged);

    // 初始化显示登录页（栈底，注销时回到这里，不重建）
    goLoginView();
}

MasteView::~MasteView()
{
    delete ui;
}

void MasteView::setCurrentUser(const QString &userId, const QString &fullName)
{
    m_currentUserId = userId;
    m_currentUserName = fullName;
}

// 视频：把 widget 压入栈顶并显示，同时更新标题
void MasteView::pushWidgetToStackView(QWidget *widget)
{
    ui->stackedWidget->addWidget(widget);
    int count = ui->stackedWidget->count();
    ui->stackedWidget->setCurrentIndex(count - 1);
    ui->labelTitle->setText(widget->windowTitle());
}

void MasteView::goLoginView()
{
    qDebug() << "goLoginView";
    LoginView *login = new LoginView(this);
    connect(login, &LoginView::loginSuccess,
            this, [this](const QString &userId, const QString &fullName) {
                setCurrentUser(userId, fullName);
                goWelcomeView();
            });
    pushWidgetToStackView(login);
}

void MasteView::goWelcomeView()
{
    qDebug() << "goWelcomeView";
    WelcomeView *welcome = new WelcomeView(this);
    connect(welcome, &WelcomeView::goDepartmentView, this, &MasteView::goDepartmentView);
    connect(welcome, &WelcomeView::goDoctorView, this, &MasteView::goDoctorView);
    connect(welcome, &WelcomeView::goPatientView, this, &MasteView::goPatientView);
    pushWidgetToStackView(welcome);
}

void MasteView::goDoctorView()
{
    qDebug() << "goDoctorView";
    pushWidgetToStackView(new DoctorView(this));
}

void MasteView::goDepartmentView()
{
    qDebug() << "goDepartmentView";
    pushWidgetToStackView(new DepartmentView(this));
}

void MasteView::goPatientView()
{
    qDebug() << "goPatientView";
    PatientView *view = new PatientView(this);
    connect(view, &PatientView::goPatientEditView, this, &MasteView::goPatientEditView);
    pushWidgetToStackView(view);
}

void MasteView::goPatientEditView(int rowNumber)
{
    qDebug() << "goPatientEditView row=" << rowNumber;
    PatientEditView *edit = new PatientEditView(rowNumber, this);
    // 视频：编辑页只发 goPreviousView，由 MasteView 统一出栈
    connect(edit, &PatientEditView::goPreviousView, this, &MasteView::goPreviousView);
    pushWidgetToStackView(edit);
}

void MasteView::goPreviousView()
{
    int count = ui->stackedWidget->count();
    if (count <= 1)
        return; // 至少保留栈底登录页
    // 视频：先切到下面一页，再 removeWidget + delete 真正释放
    ui->stackedWidget->setCurrentIndex(count - 2);
    QWidget *w = ui->stackedWidget->widget(count - 1);
    ui->stackedWidget->removeWidget(w);
    delete w;
    w = nullptr;
}

void MasteView::onStackedWidgetCurrentChanged(int index)
{
    Q_UNUSED(index);
    // 视频 part3c：按当前页标题控制“返回 / 注销”按钮显隐
    QWidget *cur = ui->stackedWidget->currentWidget();
    if (!cur)
        return;
    const QString title = cur->windowTitle();
    ui->labelTitle->setText(title);

    const bool canBack = ui->stackedWidget->count() > 1;
    ui->btBack->setEnabled(canBack);
    ui->btBack->setVisible(canBack && title != QStringLiteral("欢迎"));

    // 只有欢迎页才显示“注销”
    const bool isWelcome = (title == QStringLiteral("欢迎"));
    ui->btLogout->setVisible(isWelcome);

    if (canBack)
        ui->btBack->setText(QStringLiteral("返回"));
}

void MasteView::on_btLogout_clicked()
{
    // 视频：注销直接回上一页（栈底登录页），不要 goLoginView() 重建
    goPreviousView();
}
