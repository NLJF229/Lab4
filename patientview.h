#ifndef PATIENTVIEW_H
#define PATIENTVIEW_H

#include <QWidget>

class QLineEdit;
class QPushButton;
class QTableView;
class QLabel;

// 患者列表页（视频 PatientView）：绑定 IDatabase 的共享模型与选择模型，
// 提供查询 / 添加 / 删除 / 编辑。编辑或添加都发 goPatientEditView(row) 信号，
// 由 MasteView 压入编辑页。windowTitle 为“患者管理”。
class PatientView : public QWidget
{
    Q_OBJECT

public:
    explicit PatientView(QWidget *parent = nullptr);
    ~PatientView() override;

signals:
    void goPatientEditView(int rowNumber);

private slots:
    void onSearch();
    void onReset();
    void onAdd();
    void onEdit();
    void onDelete();
    void onSelectionChanged();

private:
    void refreshStatus();

    QTableView *m_view = nullptr;
    QLineEdit *m_searchEdit = nullptr;
    QPushButton *m_editButton = nullptr;
    QPushButton *m_deleteButton = nullptr;
    QLabel *m_statusLabel = nullptr;
    QLabel *m_emptyLabel = nullptr;
};

#endif // PATIENTVIEW_H
