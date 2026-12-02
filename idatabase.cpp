#include "idatabase.h"
#include "dbmanager.h"

#include <QDate>
#include <QDateTime>
#include <QItemSelectionModel>
#include <QModelIndex>
#include <QRandomGenerator>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlRecord>
#include <QSqlTableModel>
#include <QUuid>
#include <QVariant>

namespace {
// 患者表格模型：只改“性别”列的显示文本，EditRole 仍返回数据库里的数字编码，
// 这样 PatientEditView 的 QDataWidgetMapper(currentIndex) 映射不会被破坏。
class PatientTableModel : public QSqlTableModel
{
public:
    explicit PatientTableModel(QObject *parent, const QSqlDatabase &db)
        : QSqlTableModel(parent, db)
    {
    }

    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override
    {
        if (role == Qt::DisplayRole && index.isValid() && index.column() == 3) {
            const int sex = QSqlTableModel::data(index, Qt::EditRole).toInt();
            switch (sex) {
            case 1:
                return QStringLiteral("男");
            case 2:
                return QStringLiteral("女");
            case 0:
                return QStringLiteral("未填写");
            default:
                return QStringLiteral("未知");
            }
        }
        return QSqlTableModel::data(index, role);
    }
};

// 患者编号：当前年份 + 4 位随机数字，例如 20260317。
// 用查询做唯一性检查，避免随机碰撞导致主键冲突。
QString generateUniquePatientId()
{
    const int year = QDate::currentDate().year();
    QSqlQuery query(DbManager::instance().database());

    for (int attempt = 0; attempt < 1000; ++attempt) {
        const int suffix = QRandomGenerator::global()->bounded(10000);
        const QString candidate = QStringLiteral("%1%2")
                                      .arg(year)
                                      .arg(suffix, 4, 10, QLatin1Char('0'));

        query.prepare(QStringLiteral("SELECT COUNT(*) FROM Patient WHERE ID = ?"));
        query.addBindValue(candidate);
        if (!query.exec())
            return QString();
        query.next();
        if (query.value(0).toInt() == 0)
            return candidate;
    }
    return QString();
}
} // namespace

IDatabase::IDatabase() = default;

IDatabase &IDatabase::getInstance()
{
    static IDatabase db;
    return db;
}

bool IDatabase::initPatientModel()
{
    if (patientTableModel)
        return true; // 只初始化一次，跨页面共享

    if (!DbManager::instance().isOpen()) {
        QString err;
        if (!DbManager::instance().open(&err))
            return false;
    }

    // 视频：把模型和选择模型放在单例里，供多个页面共享
    patientTableModel = new PatientTableModel(this, DbManager::instance().database());
    patientTableModel->setTable(QStringLiteral("Patient"));
    patientTableModel->setEditStrategy(QSqlTableModel::OnManualSubmit);

    // 表头全部改为中文（列顺序按 Patient 表实际字段）
    patientTableModel->setHeaderData(0, Qt::Horizontal, QStringLiteral("患者编号"));
    patientTableModel->setHeaderData(1, Qt::Horizontal, QStringLiteral("身份证号"));
    patientTableModel->setHeaderData(2, Qt::Horizontal, QStringLiteral("姓名"));
    patientTableModel->setHeaderData(3, Qt::Horizontal, QStringLiteral("性别"));
    patientTableModel->setHeaderData(4, Qt::Horizontal, QStringLiteral("出生日期"));
    patientTableModel->setHeaderData(5, Qt::Horizontal, QStringLiteral("身高(cm)"));
    patientTableModel->setHeaderData(6, Qt::Horizontal, QStringLiteral("体重(kg)"));
    patientTableModel->setHeaderData(7, Qt::Horizontal, QStringLiteral("手机号"));
    patientTableModel->setHeaderData(8, Qt::Horizontal, QStringLiteral("年龄"));
    patientTableModel->setHeaderData(9, Qt::Horizontal, QStringLiteral("创建时间"));

    // 视频 part6a：按 NAME 列（第 2 列）升序排序
    patientTableModel->setSort(2, Qt::AscendingOrder);
    if (!patientTableModel->select()) {
        delete patientTableModel;
        patientTableModel = nullptr;
        return false;
    }

    patientSelectionModel = new QItemSelectionModel(patientTableModel, this);
    return true;
}

bool IDatabase::searchPatient(const QString &filter)
{
    if (!initPatientModel())
        return false;
    patientTableModel->setFilter(filter);
    return patientTableModel->select();
}

void IDatabase::clearPatientFilter()
{
    if (!initPatientModel())
        return;
    patientTableModel->setFilter(QString());
    patientTableModel->select();
}

bool IDatabase::deleteCurrentPatient(const QModelIndex &index)
{
    if (!initPatientModel() || !index.isValid())
        return false;
    // 视频：removeRow 只删模型，必须 submitAll 才写入数据库，最后再 select 刷新
    patientTableModel->removeRow(index.row());
    submitPatientEdit();
    patientTableModel->select();
    return true;
}

int IDatabase::addNewPatient()
{
    if (!initPatientModel())
        return -1;
    // 视频：在模型末尾 insertRow 追加一条空记录，拿到行号传给编辑页
    int row = patientTableModel->rowCount();
    if (!patientTableModel->insertRow(row))
        return -1;

    // 新增时生成“当前年份 + 4 位随机数字”的患者编号与创建时间
    const QString newId = generateUniquePatientId();
    if (newId.isEmpty())
        return -1;

    QSqlRecord rec = patientTableModel->record(row);
    rec.setValue(QStringLiteral("ID"), newId);
    rec.setValue(QStringLiteral("CREATEDTIMESTAMP"), QDateTime::currentDateTime().toString(Qt::ISODate));
    patientTableModel->setRecord(row, rec);

    QModelIndex newIndex = patientTableModel->index(row, 0);
    if (patientSelectionModel)
        patientSelectionModel->setCurrentIndex(newIndex, QItemSelectionModel::ClearAndSelect);
    return row;
}

void IDatabase::submitPatientEdit()
{
    if (patientTableModel)
        patientTableModel->submitAll(); // 视频：submitAll() 返回 void
}

void IDatabase::revertPatientEdit()
{
    if (patientTableModel)
        patientTableModel->revertAll();
}

void IDatabase::refreshPatientModel()
{
    if (patientTableModel)
        patientTableModel->select();
}

void IDatabase::logAction(const QString &event)
{
    if (!DbManager::instance().isOpen()) {
        QString err;
        if (!DbManager::instance().open(&err))
            return;
    }
    QSqlQuery query(DbManager::instance().database());
    query.prepare(QStringLiteral("INSERT INTO History (ID, USER_ID, EVENT, TIMESTAMP) VALUES (?,?,?,?)"));
    query.addBindValue(QUuid::createUuid().toString(QUuid::WithoutBraces));
    query.addBindValue(m_currentUserId.isEmpty() ? QVariant() : QVariant(m_currentUserId));
    query.addBindValue(event);
    query.addBindValue(QDateTime::currentDateTime().toString(Qt::ISODate));
    query.exec();
}
