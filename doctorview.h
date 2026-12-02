#ifndef DOCTORVIEW_H
#define DOCTORVIEW_H

#include <QWidget>

class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QSqlRelationalTableModel;
class QTableView;

// 医生管理页：按患者管理的风格提供查询 / 重置 / 添加 / 编辑 / 删除。
// DEPARTMENT_ID 是指向 Department.ID 的外键，新增和编辑时用下拉框选择合法科室。
// 新增医生编号为 D + 3 位数字，例如 D001。
class DoctorView : public QWidget
{
    Q_OBJECT

public:
    explicit DoctorView(QWidget *parent = nullptr);
    ~DoctorView() override;

private slots:
    void onSearch();
    void onReset();
    void onAdd();
    void onEdit();
    void onDelete();
    void onSelectionChanged();

private:
    void refreshModel();
    void refreshStatus();
    bool populateDepartmentCombo(QComboBox *combo, const QString &currentDepartmentId);
    QString departmentIdOfDoctor(const QString &doctorId);
    QString generateUniqueDoctorId();
    bool showDoctorDialog(const QString &title,
                          const QString &employeeNo,
                          const QString &name,
                          const QString &departmentId,
                          QString *outEmployeeNo,
                          QString *outName,
                          QString *outDepartmentId);

    QSqlRelationalTableModel *m_model = nullptr;
    QTableView *m_view = nullptr;
    QLineEdit *m_searchEdit = nullptr;
    QPushButton *m_editButton = nullptr;
    QPushButton *m_deleteButton = nullptr;
    QLabel *m_statusLabel = nullptr;
    QLabel *m_emptyLabel = nullptr;
};

#endif // DOCTORVIEW_H
