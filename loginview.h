#ifndef LOGINVIEW_H
#define LOGINVIEW_H

#include <QWidget>

namespace Ui {
class LoginView;
}

class LoginView : public QWidget
{
    Q_OBJECT

public:
    explicit LoginView(QWidget *parent = nullptr);
    ~LoginView() override;

signals:
    void loginSuccess(const QString &userId, const QString &fullName);
    void quitRequested();

private slots:
    void onLogin();
    void onQuit();

private:
    Ui::LoginView *ui;
};

#endif // LOGINVIEW_H
