#ifndef DOCTORVIEW_H
#define DOCTORVIEW_H

#include <QWidget>

class QTableView;
class QSqlTableModel;

// 医生管理页（视频 DoctorView）：用 QSqlTableModel 展示 Doctor 表。
class DoctorView : public QWidget
{
    Q_OBJECT

public:
    explicit DoctorView(QWidget *parent = nullptr);
    ~DoctorView() override;

private:
    QSqlTableModel *m_model = nullptr;
    QTableView *m_view = nullptr;
};

#endif // DOCTORVIEW_H
