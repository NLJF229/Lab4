#ifndef WELCOMEVIEW_H
#define WELCOMEVIEW_H

#include <QWidget>

// 欢迎页（视频 WelcomeView）：科室管理 / 医生管理 / 患者管理三个按钮，
// 各自发出信号，由 MasteView 压入对应页面。windowTitle 为“欢迎”。
class WelcomeView : public QWidget
{
    Q_OBJECT

public:
    explicit WelcomeView(QWidget *parent = nullptr);
    ~WelcomeView() override;

signals:
    void goDepartmentView();
    void goDoctorView();
    void goPatientView();
};

#endif // WELCOMEVIEW_H
