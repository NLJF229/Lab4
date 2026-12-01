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
    w.show(); // 显示主窗口，才能可靠检查按钮的 isVisible() 显隐状态
    auto *stack = w.findChild<QStackedWidget *>();
    auto *btBack = w.findChild<QPushButton *>(QStringLiteral("btBack"));
    auto *btLogout = w.findChild<QPushButton *>(QStringLiteral("btLogout"));
    check(QStringLiteral("存在返回按钮 btBack"), btBack != nullptr);
    check(QStringLiteral("存在注销按钮 btLogout"), btLogout != nullptr);

    check(QStringLiteral("初始栈只有登录页(count=1)"), stack && stack->count() == 1);
    check(QStringLiteral("初始页标题=欢迎登录"),
          stack && stack->currentWidget() && stack->currentWidget()->windowTitle() == QStringLiteral("欢迎登录"));
    // 视频 part3c：登录页两个按钮都不显示
    check(QStringLiteral("登录页隐藏返回按钮"), btBack && !btBack->isVisible());
    check(QStringLiteral("登录页隐藏注销按钮"), btLogout && !btLogout->isVisible());

    // 触发登录成功信号（跳过密码校验细节，直接走 MasteView 的链路）
    LoginView *login = qobject_cast<LoginView *>(stack->widget(0));
    check(QStringLiteral("栈底是 LoginView"), login != nullptr);
    if (login) {
        emit login->loginSuccess(QStringLiteral("1"), QStringLiteral("Test"));
        check(QStringLiteral("登录后栈=2"), stack->count() == 2);
        check(QStringLiteral("当前页=欢迎"),
              stack->currentWidget()->windowTitle() == QStringLiteral("欢迎"));
        // 视频 part3c：欢迎页不显示返回、只显示注销
        check(QStringLiteral("欢迎页隐藏返回按钮"), btBack && !btBack->isVisible());
        check(QStringLiteral("欢迎页显示注销按钮"), btLogout && btLogout->isVisible());

        WelcomeView *welcome = qobject_cast<WelcomeView *>(stack->widget(1));
        check(QStringLiteral("欢迎页是 WelcomeView"), welcome != nullptr);
        if (welcome) {
            emit welcome->goPatientView();
            check(QStringLiteral("患者管理压栈后 count=3"), stack->count() == 3);
            check(QStringLiteral("当前页=患者管理"),
                  stack->currentWidget()->windowTitle() == QStringLiteral("患者管理"));
            // 患者页：返回与注销图标都显示（右上角随时可退出）
            check(QStringLiteral("患者页显示返回按钮"), btBack && btBack->isVisible());
            check(QStringLiteral("患者页显示注销图标"), btLogout && btLogout->isVisible());

            PatientView *pv = qobject_cast<PatientView *>(stack->widget(2));
            check(QStringLiteral("患者页是 PatientView"), pv != nullptr);
            if (pv) {
                emit pv->goPatientEditView(0);
                check(QStringLiteral("编辑页压栈后 count=4"), stack->count() == 4);
                check(QStringLiteral("当前页=编辑患者信息"),
                      stack->currentWidget()->windowTitle() == QStringLiteral("编辑患者信息"));

                PatientEditView *ev = qobject_cast<PatientEditView *>(stack->widget(3));
                if (ev) emit ev->goPreviousView(); // 出栈
                check(QStringLiteral("编辑页返回后 count=3"), stack->count() == 3);
                check(QStringLiteral("编辑页返回后当前页=患者管理"),
                      stack->currentWidget()->windowTitle() == QStringLiteral("患者管理"));

                // ★ 核心修复验证：直接点击顶部“返回”按钮 btBack，应能弹出患者页回到欢迎页
                if (btBack) btBack->click();
                check(QStringLiteral("点击btBack后 count=2"), stack->count() == 2);
                check(QStringLiteral("点击btBack后回到欢迎页"),
                      stack->currentWidget()->windowTitle() == QStringLiteral("欢迎"));

                // 视频 part3c 遗留 bug：注销回登录页后“返回”不能再冒出来
                if (btLogout) btLogout->click();
                check(QStringLiteral("注销后 count=1（回到登录页）"), stack->count() == 1);
                check(QStringLiteral("注销后隐藏返回按钮"), btBack && !btBack->isVisible());
                check(QStringLiteral("注销后隐藏注销按钮"), btLogout && !btLogout->isVisible());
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
