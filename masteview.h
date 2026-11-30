#ifndef MASTEVIEW_H
#define MASTEVIEW_H

#include <QWidget>
#include <QSqlTableModel>

QT_BEGIN_NAMESPACE
namespace Ui {
class MasteView;
}
QT_END_NAMESPACE

class QComboBox;
class QDateEdit;
class QDoubleSpinBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QSpinBox;
class QTableView;

// 主窗口：用 QStackedWidget 在同一个窗口里切换首页 / 患者列表 / 患者编辑页。
class MasteView : public QWidget
{
    Q_OBJECT

public:
    explicit MasteView(QWidget *parent = nullptr);
    ~MasteView() override;

    void setCurrentUser(const QString &userId, const QString &fullName);

signals:
    void logoutRequested();

private slots:
    void showHome();
    void showPatientList();
    void prepareNewPatient();
    void prepareEditPatient();
    void savePatient();
    void filterPatients();
    void deletePatient();
    void onPatientSelectionChanged();

private:
    void buildHomePage();
    void buildPatientListPage();
    void buildPatientEditPage();
    void setPage(int page, const QString &title);
    void fillPatientForm(const QSqlRecord &record);
    void clearPatientForm();
    bool validatePatientForm();
    void updateEmptyState();
    void setListStatus(const QString &message);

    Ui::MasteView *ui;

    QWidget *m_homePage = nullptr;
    QWidget *m_listPage = nullptr;
    QWidget *m_editPage = nullptr;

    QSqlTableModel *m_patientModel = nullptr;
    QTableView *m_patientView = nullptr;
    QLineEdit *m_searchEdit = nullptr;
    QLabel *m_statusLabel = nullptr;
    QLabel *m_emptyLabel = nullptr;
    QLabel *m_userLabel = nullptr;
    QPushButton *m_editButton = nullptr;
    QPushButton *m_deleteButton = nullptr;

    QLineEdit *m_idEdit = nullptr;
    QLineEdit *m_nameEdit = nullptr;
    QLineEdit *m_idCardEdit = nullptr;
    QComboBox *m_sexCombo = nullptr;
    QDateEdit *m_dobEdit = nullptr;
    QDoubleSpinBox *m_heightSpin = nullptr;
    QDoubleSpinBox *m_weightSpin = nullptr;
    QLineEdit *m_mobileEdit = nullptr;
    QSpinBox *m_ageSpin = nullptr;
    QLabel *m_createdLabel = nullptr;

    bool m_editingExisting = false;
    QString m_currentUserId;
    QString m_currentUserName;
    QString m_pendingStatus;
};

#endif // MASTEVIEW_H
