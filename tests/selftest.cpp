// 数据一致性自检：用与界面相同的 SQL 路径验证登录、增、查、改、删及异常场景。
#include "../dbmanager.h"

#include <QCoreApplication>
#include <QDate>
#include <QDebug>
#include <QDateTime>
#include <QFile>
#include <QRandomGenerator>
#include <QSqlError>
#include <QSqlQuery>
#include <QStringList>
#include <QTextStream>

namespace {
QStringList results;

void check(const QString &name, bool ok, const QString &detail = QString())
{
    results << QStringLiteral("[%1] %2%3")
                   .arg(ok ? QStringLiteral("PASS") : QStringLiteral("FAIL"), name,
                        detail.isEmpty() ? QString() : QStringLiteral(" - ") + detail);
}
} // namespace

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    QString dbError;
    const bool opened = DbManager::instance().open(&dbError);
    check(QStringLiteral("数据库连接"), opened, opened ? DbManager::instance().databasePath() : dbError);
    if (!opened) {
        for (const auto &line : results)
            qWarning().noquote() << line;
        return 1;
    }

    const auto db = DbManager::instance().database();
    const QStringList tables = db.tables();
    check(QStringLiteral("5 张表存在"),
          tables.contains(QStringLiteral("User")) && tables.contains(QStringLiteral("Patient"))
              && tables.contains(QStringLiteral("Doctor")) && tables.contains(QStringLiteral("Department"))
              && tables.contains(QStringLiteral("History")),
          tables.join(QStringLiteral(", ")));

    // 登录：正确凭据 / 错误凭据
    QSqlQuery login(db);
    login.prepare(QStringLiteral("SELECT ID, FULLNAME FROM User WHERE USERNAME = ? AND PASSWORD = ?"));
    login.addBindValue(QStringLiteral("admin"));
    login.addBindValue(QStringLiteral("123456"));
    login.exec();
    check(QStringLiteral("正确凭据登录成功"), login.next());

    QSqlQuery wrong(db);
    wrong.prepare(QStringLiteral("SELECT ID FROM User WHERE USERNAME = ? AND PASSWORD = ?"));
    wrong.addBindValue(QStringLiteral("admin"));
    wrong.addBindValue(QStringLiteral("wrong-password"));
    wrong.exec();
    check(QStringLiteral("错误凭据被拒绝"), !wrong.next());

    // 新增：当前年份 + 4 位随机数字编号 + 创建时间 + 必填字段
    const QString id = QStringLiteral("%1%2")
                           .arg(QDate::currentDate().year())
                           .arg(QRandomGenerator::global()->bounded(10000),
                                4, 10, QLatin1Char('0'));
    const QString created = QDateTime::currentDateTime().toString(Qt::ISODate);
    QSqlQuery insert(db);
    insert.prepare(QStringLiteral("INSERT INTO Patient (ID, ID_CARD, NAME, SEX, DOB, HEIGHT, WEIGHT, "
                                  "MOBILEPHONE, AGE, CREATEDTIMESTAMP) VALUES (?,?,?,?,?,?,?,?,?,?)"));
    insert.addBindValue(id);
    insert.addBindValue(QStringLiteral("440101199001011234"));
    insert.addBindValue(QStringLiteral("自检患者"));
    insert.addBindValue(1);
    insert.addBindValue(QStringLiteral("1990-01-01"));
    insert.addBindValue(170.5);
    insert.addBindValue(65.0);
    insert.addBindValue(QStringLiteral("13800138000"));
    insert.addBindValue(36);
    insert.addBindValue(created);
    check(QStringLiteral("新增患者"), insert.exec(), insert.lastError().text());

    QSqlQuery count(db);
    count.prepare(QStringLiteral("SELECT COUNT(*) FROM Patient WHERE ID = ?"));
    count.addBindValue(id);
    count.exec();
    count.next();
    check(QStringLiteral("新增后数据库可查到记录"), count.value(0).toInt() == 1);

    // 查询：命中与无结果
    QSqlQuery found(db);
    found.prepare(QStringLiteral("SELECT COUNT(*) FROM Patient WHERE instr(NAME, ?) > 0"));
    found.addBindValue(QStringLiteral("自检"));
    found.exec();
    found.next();
    check(QStringLiteral("查询命中"), found.value(0).toInt() >= 1);

    QSqlQuery missing(db);
    missing.prepare(QStringLiteral("SELECT COUNT(*) FROM Patient WHERE instr(NAME, ?) > 0"));
    missing.addBindValue(QStringLiteral("不存在的患者XYZ"));
    missing.exec();
    missing.next();
    check(QStringLiteral("查询无结果返回 0 条"), missing.value(0).toInt() == 0);

    // 修改后刷新一致性
    QSqlQuery update(db);
    update.prepare(QStringLiteral("UPDATE Patient SET NAME = ?, AGE = ? WHERE ID = ?"));
    update.addBindValue(QStringLiteral("自检患者-已修改"));
    update.addBindValue(37);
    update.addBindValue(id);
    check(QStringLiteral("修改患者"), update.exec(), update.lastError().text());

    QSqlQuery verify(db);
    verify.prepare(QStringLiteral("SELECT NAME, AGE, CREATEDTIMESTAMP FROM Patient WHERE ID = ?"));
    verify.addBindValue(id);
    verify.exec();
    verify.next();
    check(QStringLiteral("修改后数据库内容一致"),
          verify.value(0).toString() == QStringLiteral("自检患者-已修改")
              && verify.value(1).toInt() == 37
              && verify.value(2).toString() == created);

    // 外键完整性
    QSqlQuery fk(db);
    fk.exec(QStringLiteral("PRAGMA foreign_key_check"));
    check(QStringLiteral("外键完整性检查"), !fk.next());

    // 删除（清理自检数据）
    QSqlQuery del(db);
    del.prepare(QStringLiteral("DELETE FROM Patient WHERE ID = ?"));
    del.addBindValue(id);
    check(QStringLiteral("删除患者"), del.exec(), del.lastError().text());
    check(QStringLiteral("删除影响 1 行"), del.numRowsAffected() == 1);

    count.prepare(QStringLiteral("SELECT COUNT(*) FROM Patient WHERE ID = ?"));
    count.addBindValue(id);
    count.exec();
    count.next();
    check(QStringLiteral("删除后数据库无残留"), count.value(0).toInt() == 0);

    QFile report(QStringLiteral("selftest_report.txt"));
    if (report.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&report);
        for (const auto &line : results)
            out << line << Qt::endl;
    }

    bool allPassed = true;
    for (const auto &line : results) {
        qInfo().noquote() << line;
        if (line.startsWith(QStringLiteral("[FAIL]")))
            allPassed = false;
    }
    return allPassed ? 0 : 1;
}
