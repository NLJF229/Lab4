#ifndef DEPARTMENTVIEW_H
#define DEPARTMENTVIEW_H

#include <QWidget>

class QTableView;
class QSqlTableModel;

// 科室管理页（视频 DepartmentView）：用 QSqlTableModel 展示 Department 表。
class DepartmentView : public QWidget
{
    Q_OBJECT

public:
    explicit DepartmentView(QWidget *parent = nullptr);
    ~DepartmentView() override;

private:
    QSqlTableModel *m_model = nullptr;
    QTableView *m_view = nullptr;
};

#endif // DEPARTMENTVIEW_H
