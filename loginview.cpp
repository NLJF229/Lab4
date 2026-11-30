#include "loginview.h"
#include "ui_loginview.h"

#include "dbmanager.h"

#include <QMessageBox>
#include <QSqlError>
#include <QSqlQuery>

LoginView::LoginView(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::LoginView)
{
    ui->setupUi(this);

    setWindowTitle(QStringLiteral("诊疗系统 - 登录"));
    ui->lineEdit->setPlaceholderText(QStringLiteral("请输入用户名"));
    ui->lineEdit_2->setPlaceholderText(QStringLiteral("请输入密码"));
    ui->lineEdit_2->setEchoMode(QLineEdit::Password);
    ui->pushButton->setText(QStringLiteral("退出"));
    ui->pushButton_2->setDefault(true);

    connect(ui->pushButton_2, &QPushButton::clicked, this, &LoginView::onLogin);
    connect(ui->lineEdit_2, &QLineEdit::returnPressed, this, &LoginView::onLogin);
    connect(ui->pushButton, &QPushButton::clicked, this, &LoginView::onQuit);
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
        ui->lineEdit_2->clear();
        emit loginSuccess(userId, fullName);
        return;
    }

    QMessageBox::warning(this, QStringLiteral("登录失败"),
                         QStringLiteral("用户名或密码错误，请重新输入。"));
    ui->lineEdit_2->clear();
    ui->lineEdit_2->setFocus();
}

void LoginView::onQuit()
{
    emit quitRequested();
}
