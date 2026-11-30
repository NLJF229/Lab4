#include "dbmanager.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSqlError>
#include <QSqlQuery>

namespace {
constexpr const char *kConnectionName = "lab4_main";
}

DbManager::DbManager() = default;

DbManager &DbManager::instance()
{
    static DbManager manager;
    return manager;
}

QString DbManager::resolveDatabasePath() const
{
    // 从运行目录向上找 Lab4.db，兼容 Qt Creator 的 build/.../debug 目录结构。
    QDir dir(QCoreApplication::applicationDirPath());
    for (int i = 0; i < 6; ++i) {
        const QString candidate = dir.filePath(QStringLiteral("Lab4.db"));
        if (QFile::exists(candidate))
            return QDir::cleanPath(QFileInfo(candidate).absoluteFilePath());
        if (!dir.cdUp())
            break;
    }
    const QString current = QDir::current().filePath(QStringLiteral("Lab4.db"));
    if (QFile::exists(current))
        return QDir::cleanPath(QFileInfo(current).absoluteFilePath());
    return QDir::cleanPath(QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("Lab4.db")));
}

bool DbManager::open(QString *error)
{
    if (m_db.isValid() && m_db.isOpen())
        return true;

    m_path = resolveDatabasePath();
    if (!QFile::exists(m_path)) {
        if (error)
            *error = QStringLiteral("找不到数据库文件 Lab4.db：\n%1\n请将数据库放在工程上一级目录或程序目录中。").arg(m_path);
        return false;
    }

    if (QSqlDatabase::contains(kConnectionName))
        m_db = QSqlDatabase::database(kConnectionName, false);
    else
        m_db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), kConnectionName);

    m_db.setDatabaseName(m_path);
    if (!m_db.open()) {
        if (error)
            *error = QStringLiteral("数据库连接失败：%1").arg(m_db.lastError().text());
        return false;
    }

    // SQLite 默认不开启外键约束，这里显式开启，保证 Doctor/History 的外键生效。
    QSqlQuery pragma(m_db);
    if (!pragma.exec(QStringLiteral("PRAGMA foreign_keys = ON"))) {
        if (error)
            *error = QStringLiteral("开启外键约束失败：%1").arg(pragma.lastError().text());
        return false;
    }

    if (!m_db.tables().contains(QStringLiteral("Patient"))) {
        if (error)
            *error = QStringLiteral("数据库 %1 中缺少 Patient 表，请先同步模型到数据库。").arg(m_path);
        return false;
    }
    return true;
}
