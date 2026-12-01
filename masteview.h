#ifndef MASTEVIEW_H
#define MASTEVIEW_H

#include <QWidget>

QT_BEGIN_NAMESPACE
namespace Ui {
class MasteView;
}
QT_END_NAMESPACE

// 主窗口（视频 MasteView）：把 QStackedWidget 当“栈”用——
// goXXXView() 把新页面压栈并显示栈顶，goPreviousView() 弹出并 delete 栈顶。
// 所有页面切换都由它统一负责，子页面只发信号。
class MasteView : public QWidget
{
    Q_OBJECT

public:
    explicit MasteView(QWidget *parent = nullptr);
    ~MasteView() override;

public slots:
    void setCurrentUser(const QString &userId, const QString &fullName);

private slots:
    void goLoginView();
    void goWelcomeView();
    void goDoctorView();
    void goDepartmentView();
    void goPatientView();
    void goPatientEditView(int rowNumber);
    void goPreviousView();
    void onStackedWidgetCurrentChanged(int index);
    void on_btBack_clicked();
    void on_btLogout_clicked();

private:
    void pushWidgetToStackView(QWidget *widget);

    Ui::MasteView *ui;
    QString m_currentUserId;
    QString m_currentUserName;
};

#endif // MASTEVIEW_H
