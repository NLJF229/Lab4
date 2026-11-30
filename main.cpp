#include "masteview.h"
#include "loginview.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    LoginView loginView;
    MasteView mainWindow;

    QObject::connect(&loginView, &LoginView::loginSuccess,
                     &mainWindow, [&mainWindow, &loginView](const QString &userId, const QString &fullName) {
                         mainWindow.setCurrentUser(userId, fullName);
                         loginView.hide();
                         mainWindow.show();
                     });

    QObject::connect(&mainWindow, &MasteView::logoutRequested,
                     &mainWindow, [&mainWindow, &loginView]() {
                         mainWindow.hide();
                         loginView.show();
                     });

    QObject::connect(&loginView, &LoginView::quitRequested, &loginView, &QWidget::close);

    loginView.show();
    return app.exec();
}
