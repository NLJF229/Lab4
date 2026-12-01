#include "masteview.h"
#include "loginview.h"
#include "welcomeview.h"
#include "patientview.h"
#include "patienteditview.h"
#include "idatabase.h"
#include "dbmanager.h"

#include <QApplication>
#include <QDebug>
#include <QFile>
#include <QTextStream>
#include <QStringConverter>
#include <QLineEdit>
#include <QPushButton>
#include <QStackedWidget>
#include <QTimer>

// 无界面联动测试：验证视频栈式页面切换链路
// 登录页 -> 欢迎页 -> 患者列表 -> 编辑页 -> 逐级返回出栈
int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QStringList results;
    bool ok = true;
    auto check = [&](const QString &name, bool pass) {
        results << QStringLiteral("%1: %2").arg(pass ? QStringLiteral("PASS") : QStringLiteral("FAIL"), name);
        if (!pass) ok = false;
        qInfo().noquote() << results.last();
    };

    QString dbErr;
    check(QStringLiteral("数据库可打开"), DbManager::instance().open(&dbErr));

    MasteView w;
    auto *stack = w.findChild<QStackedWidget *>();
    check(QStringLiteral("初始栈只有登录页(count=1)"), stack && stack->count() == 1);
    check(QStringLiteral("初始页标题=欢迎登录"),
          stack && stack->currentWidget() && stack->currentWidget()->windowTitle() == QStringLiteral("欢迎登录"));

    // 触发登录成功信号（跳过密码校验细节，直接走 MasteView 的链路）
    LoginView *login = qobject_cast<LoginView *>(stack->widget(0));
    check(QStringLiteral("栈底是 LoginView"), login != nullptr);
    if (login) {
        emit login->loginSuccess(QStringLiteral("1"), QStringLiteral("Test"));
        check(QStringLiteral("登录后栈=2"), stack->count() == 2);
        check(QStringLiteral("当前页=欢迎"),
              stack->currentWidget()->windowTitle() == QStringLiteral("欢迎"));

        WelcomeView *welcome = qobject_cast<WelcomeView *>(stack->widget(1));
        check(QStringLiteral("欢迎页是 WelcomeView"), welcome != nullptr);
        if (welcome) {
            emit welcome->goPatientView();
            check(QStringLiteral("患者管理压栈后 count=3"), stack->count() == 3);
            check(QStringLiteral("当前页=患者管理"),
                  stack->currentWidget()->windowTitle() == QStringLiteral("患者管理"));

            PatientView *pv = qobject_cast<PatientView *>(stack->widget(2));
            check(QStringLiteral("患者页是 PatientView"), pv != nullptr);
            if (pv) {
                emit pv->goPatientEditView(0);
                check(QStringLiteral("编辑页压栈后 count=4"), stack->count() == 4);
                check(QStringLiteral("当前页=编辑患者信息"),
                      stack->currentWidget()->windowTitle() == QStringLiteral("编辑患者信息"));

                PatientEditView *ev = qobject_cast<PatientEditView *>(stack->widget(3));
                if (ev) emit ev->goPreviousView(); // 出栈
                check(QStringLiteral("返回后 count=3"), stack->count() == 3);
                check(QStringLiteral("返回后当前页=患者管理"),
                      stack->currentWidget()->windowTitle() == QStringLiteral("患者管理"));
            }
        }
    }

    QFile f(QStringLiteral("uitest_report.txt"));
    if (f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&f);
        out.setEncoding(QStringConverter::Utf8);
        for (const auto &line : results) out << line << Qt::endl;
    }
    qInfo().noquote() << (ok ? QStringLiteral("ALL PASS") : QStringLiteral("HAS FAIL"));
    return ok ? 0 : 1;
}
