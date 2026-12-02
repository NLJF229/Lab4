#ifndef DEPARTMENTVIEW_H
#define DEPARTMENTVIEW_H

#include <QWidget>

class QLabel;
class QLineEdit;
class QPushButton;
class QSqlTableModel;
class QTableView;

// 科室管理页：按患者管理的风格提供查询 / 重置 / 添加 / 编辑 / 删除。
// Department 是 Doctor 的父表，删除前会检查是否仍有医生引用该科室。
class DepartmentView : public QWidget
{
    Q_OBJECT

public:
    explicit DepartmentView(QWidget *parent = nullptr);
    ~DepartmentView() override;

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
    int doctorCountOfDepartment(const QString &departmentId) const;

    QSqlTableModel *m_model = nullptr;
    QTableView *m_view = nullptr;
    QLineEdit *m_searchEdit = nullptr;
    QPushButton *m_editButton = nullptr;
    QPushButton *m_deleteButton = nullptr;
    QLabel *m_statusLabel = nullptr;
    QLabel *m_emptyLabel = nullptr;
};

#endif // DEPARTMENTVIEW_H
