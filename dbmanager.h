#ifndef DBMANAGER_H
#define DBMANAGER_H

#include <QSqlDatabase>
#include <QString>

// 单例：统一管理 SQLite 连接，避免各处重复创建连接。
class DbManager
{
public:
    static DbManager &instance();

    bool open(QString *error = nullptr);
    QSqlDatabase database() const { return m_db; }
    QString databasePath() const { return m_path; }
    bool isOpen() const { return m_db.isValid() && m_db.isOpen(); }

    DbManager(const DbManager &) = delete;
    DbManager &operator=(const DbManager &) = delete;

private:
    DbManager();
    QString resolveDatabasePath() const;

    QSqlDatabase m_db;
    QString m_path;
};

#endif // DBMANAGER_H
