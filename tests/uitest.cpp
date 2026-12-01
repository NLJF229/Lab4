// 无界面 UI 联动检查：直接触发登录按钮对应的槽，验证信号、主窗口显示与页面切换。
#include "../loginview.h"
#include "../masteview.h"

#include <QApplication>
#include <QDebug>
#include <QFile>
#include <QLineEdit>
#include <QTextStream>
#include <QMetaObject>
#include <QPushButton>
#include <QStackedWidget>
#include <QTimer>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    LoginView login;
    MasteView mainWindow;
    bool loginOk = false;

    QObject::connect(&login, &LoginView::loginSuccess,
                     &mainWindow, [&](const QString &userId, const QString &fullName) {
                         loginOk = true;
                         mainWindow.setCurrentUser(userId, fullName);
                         login.hide();
                         mainWindow.show();
                         qInfo().noquote() << QStringLiteral("LOGIN_SIGNAL userId=%1 name=%2").arg(userId, fullName);
                     });

    QLineEdit *userEdit = login.findChild<QLineEdit *>(QStringLiteral("lineEdit"));
    QLineEdit *passEdit = login.findChild<QLineEdit *>(QStringLiteral("lineEdit_2"));
    userEdit->setText(QStringLiteral("admin"));
    passEdit->setText(QStringLiteral("123456"));

    QMetaObject::invokeMethod(&login, "onLogin");

    QTimer::singleShot(1200, [&]() {
        QStackedWidget *stack = mainWindow.findChild<QStackedWidget *>();
        const QString result = QStringLiteral("%1\nstackedWidget page=%2 count=%3\n")
                                   .arg(loginOk ? QStringLiteral("PASS: 登录信号触发并显示主窗口")
                                                : QStringLiteral("FAIL: 登录信号未触发"))
                                   .arg(stack ? stack->currentIndex() : -1)
                                   .arg(stack ? stack->count() : -1);
        QFile report(QStringLiteral("uitest_report.txt"));
        if (report.open(QIODevice::WriteOnly | QIODevice::Text)) {
            QTextStream out(&report);
            out << result;
        }
        qInfo().noquote() << result;
        app.quit();
    });

    return app.exec();
}
