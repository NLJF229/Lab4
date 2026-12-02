#ifndef IDATABASE_H
#define IDATABASE_H

#include <QObject>

class QSqlTableModel;
class QItemSelectionModel;
class QModelIndex;
class QString;

// 视频中的 IDatabase 单例：集中管理患者表的 QSqlTableModel / QItemSelectionModel，
// 让患者列表页与编辑页共享同一个模型（页面切走即销毁，模型必须放在公共处）。
// 底层数据库连接复用 DbManager，兼容原有自检程序。
class IDatabase : public QObject
{
    Q_OBJECT

public:
    static IDatabase &getInstance();
    static IDatabase &instance() { return getInstance(); } // 兼容旧调用

    // 共享模型（public，供 PatientView / PatientEditView 直接访问）
    QSqlTableModel *patientTableModel = nullptr;
    QItemSelectionModel *patientSelectionModel = nullptr;

    // 初始化 patientTableModel / patientSelectionModel（关联 Patient 表、排序、select）
    bool initPatientModel();

    // 查询：setFilter 传的是不含 WHERE 关键字的 WHERE 子句
    bool searchPatient(const QString &filter);
    void clearPatientFilter();

    // 删除当前选中行（removeRow + submitAll + select）
    bool deleteCurrentPatient(const QModelIndex &index);

    // 新增：在模型末尾追加一行，并生成“当前年份 + 4 位随机数字”编号与创建时间，返回新行号
    int addNewPatient();

    // 提交 / 撤销模型改动
    void submitPatientEdit();
    void revertPatientEdit();

    // 刷新模型
    void refreshPatientModel();

    // 记录操作日志到 History 表（USER_ID 关联当前登录用户）
    void logAction(const QString &event);
    void setCurrentUser(const QString &userId) { m_currentUserId = userId; }

    IDatabase(const IDatabase &) = delete;
    IDatabase &operator=(const IDatabase &) = delete;

private:
    IDatabase();
    ~IDatabase() = default;

    QString m_currentUserId;
};

#endif // IDATABASE_H
