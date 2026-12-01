#include "idatabase.h"
#include "dbmanager.h"

#include <QDateTime>
#include <QItemSelectionModel>
#include <QSqlQuery>
#include <QSqlRecord>
#include <QSqlTableModel>
#include <QUuid>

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
    patientTableModel = new QSqlTableModel(this, DbManager::instance().database());
    patientTableModel->setTable(QStringLiteral("Patient"));
    patientTableModel->setEditStrategy(QSqlTableModel::OnManualSubmit);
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

    // 视频 part6d：新增时自动生成 UUID 与创建时间，用 setValue 写字段（字段名须与列名一致）
    QSqlRecord rec = patientTableModel->record(row);
    rec.setValue(QStringLiteral("ID"), QUuid::createUuid().toString(QUuid::WithoutBraces));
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
