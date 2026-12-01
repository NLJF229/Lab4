#include "loginview.h"
#include "ui_loginview.h"

#include "appconfig.h"
#include "dbmanager.h"
#include "idatabase.h"

#include <QMessageBox>
#include <QSqlError>
#include <QSqlQuery>

LoginView::LoginView(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::LoginView)
{
    ui->setupUi(this);

    // 视频 part3c：MasteView 按 windowTitle 控制按钮显隐，登录页标题用“欢迎登录”
    setWindowTitle(QStringLiteral("欢迎登录"));
    ui->lineEdit->setPlaceholderText(QStringLiteral("请输入用户名"));
    ui->lineEdit_2->setPlaceholderText(QStringLiteral("请输入密码"));
    ui->lineEdit_2->setEchoMode(QLineEdit::Password);
    ui->pushButton->setText(QStringLiteral("注册"));
    ui->pushButton_2->setDefault(true);

    // 视频要求：登录页显示开发者学号与姓名
    ui->labelDeveloper->setText(QStringLiteral("开发者：%1  %2")
                                    .arg(AppConfig::kStudentId, AppConfig::kStudentName));

    connect(ui->pushButton_2, &QPushButton::clicked, this, &LoginView::onLogin);
    connect(ui->lineEdit_2, &QLineEdit::returnPressed, this, &LoginView::onLogin);
    connect(ui->pushButton, &QPushButton::clicked, this, &LoginView::onSignUp);
}

LoginView::~LoginView()
{
    delete ui;
}

void LoginView::onLogin()
{
    const QString username = ui->lineEdit->text().trimmed();
    const QString password = ui->lineEdit_2->text();

    if (username.isEmpty() || password.isEmpty()) {
        QMessageBox::warning(this, QStringLiteral("输入不完整"),
                             QStringLiteral("请输入用户名和密码。"));
        return;
    }

    QString dbError;
    if (!DbManager::instance().open(&dbError)) {
        QMessageBox::critical(this, QStringLiteral("数据库错误"), dbError);
        return;
    }

    QSqlQuery query(DbManager::instance().database());
    query.prepare(QStringLiteral("SELECT ID, FULLNAME FROM User WHERE USERNAME = ? AND PASSWORD = ?"));
    query.addBindValue(username);
    query.addBindValue(password);
    if (!query.exec()) {
        QMessageBox::critical(this, QStringLiteral("查询失败"),
                              QStringLiteral("登录查询失败：%1").arg(query.lastError().text()));
        return;
    }

    if (query.next()) {
        const QString userId = query.value(0).toString();
        const QString fullName = query.value(1).toString();
        IDatabase::getInstance().setCurrentUser(userId);
        IDatabase::getInstance().logAction(QStringLiteral("用户登录系统"));
        ui->lineEdit_2->clear();
        emit loginSuccess(userId, fullName);
        return;
    }

    QMessageBox::warning(this, QStringLiteral("登录失败"),
                         QStringLiteral("用户名或密码错误，请重新输入。"));
    ui->lineEdit_2->clear();
    ui->lineEdit_2->setFocus();
}

void LoginView::onSignUp()
{
    QMessageBox::information(this, QStringLiteral("注册"),
                             QStringLiteral("注册功能暂未开放。"));
}
