#include "DeletedMessages.hpp"

#include "Core/Logging.hpp"
#include "DatabaseManager.hpp"
#include "MessageRepository.hpp"
#include "Transaction.hpp"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QSettings>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QStringList>
#include <QVariant>

namespace Acheron {
namespace Storage {
namespace DeletedMessages {

namespace {

const QStringList Tables = { "messages", "attachments", "users" };

QString filePath(Core::Snowflake accountId)
{
    return QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)).filePath(QString("deleted_messages_%1.sqlite").arg(accountId.toString()));
}

bool run(const QSqlDatabase &db, const QString &sql, const QVariantList &values = {})
{
    QSqlQuery query(db);
    query.prepare(sql);
    for (const QVariant &value : values)
        query.addBindValue(value);
    if (query.exec())
        return true;
    qCWarning(LogDB) << "DeletedMessages:" << query.lastError().text();
    return false;
}

QStringList columnsOf(const QSqlDatabase &db, const QString &schema, const QString &table)
{
    QStringList columns;
    QSqlQuery query(db);
    query.exec(QString("PRAGMA %1.table_info(%2)").arg(schema, table));
    while (query.next())
        columns.append(query.value(1).toString());
    return columns;
}

bool isAttached(const QSqlDatabase &db)
{
    QSqlQuery query(db);
    query.exec("PRAGMA database_list");
    while (query.next()) {
        if (query.value(1).toString() == "kept")
            return true;
    }
    return false;
}

// its tables are those of the cache, also after that got new columns
bool attach(const QSqlDatabase &db, Core::Snowflake accountId)
{
    if (isAttached(db))
        return true;
    if (!run(db, "ATTACH DATABASE ? AS kept", { filePath(accountId) }))
        return false;

    QSqlQuery query(db);
    query.exec("PRAGMA kept.journal_mode = WAL");
    query.exec("PRAGMA kept.synchronous = NORMAL");
    query.exec("PRAGMA kept.cache_size = -256"); // KiB
    for (const QString &table : Tables) {
        if (!run(db, QString("CREATE TABLE IF NOT EXISTS kept.%1 AS SELECT * FROM main.%1 WHERE 0").arg(table)) ||
            !run(db, QString("CREATE UNIQUE INDEX IF NOT EXISTS kept.idx_%1_id ON %1(id)").arg(table)))
            return false;
        QStringList wanted = columnsOf(db, "main", table);
        if (table == "messages")
            wanted.append("kept_at");
        const QStringList present = columnsOf(db, "kept", table);
        for (const QString &column : std::as_const(wanted)) {
            if (!present.contains(column) && !run(db, QString("ALTER TABLE kept.%1 ADD COLUMN \"%2\"").arg(table, column)))
                return false;
        }
    }
    return true;
}

QString columnList(const QSqlDatabase &db, const QString &table)
{
    return '"' + columnsOf(db, "main", table).join("\", \"") + '"';
}

} // namespace

void restore(QSqlDatabase &cache, Core::Snowflake accountId)
{
    if (!QFile::exists(filePath(accountId)))
        return;
    if (!QSettings().value("chat/keep_deleted_messages", false).toBool()) {
        removeAll(accountId);
        return;
    }
    if (!attach(cache, accountId))
        return;

    Transaction txn(cache);
    const int daysKept = QSettings().value(DaysKeptKey, DefaultDaysKept).toInt();
    if (daysKept > Forever)
        run(cache, "DELETE FROM kept.messages WHERE kept_at < ?", { QDateTime::currentDateTimeUtc().addDays(-daysKept).toMSecsSinceEpoch() });
    run(cache, "DELETE FROM kept.attachments WHERE message_id NOT IN (SELECT id FROM kept.messages)");
    run(cache, "DELETE FROM kept.users WHERE id NOT IN (SELECT author_id FROM kept.messages)");
    for (const QString &table : Tables) {
        const QString columns = columnList(cache, table);
        run(cache, QString("INSERT OR IGNORE INTO main.%1 (%2) SELECT %2 FROM kept.%1").arg(table, columns));
    }
    txn.commit();
}

void keep(QSqlDatabase &cache, Core::Snowflake accountId, Core::Snowflake messageId)
{
    if (!attach(cache, accountId))
        return;

    const auto id = static_cast<qint64>(messageId);
    const qint64 now = QDateTime::currentMSecsSinceEpoch();
    const QString columns = columnList(cache, "messages");
    const QString repliedTo = "(SELECT referenced_message_id FROM main.messages WHERE id = ?)";

    Transaction txn(cache);
    run(cache, QString("INSERT OR REPLACE INTO kept.messages (%1, kept_at) SELECT %1, ? FROM main.messages WHERE id = ?").arg(columns), { now, id });
    // the one it replies to is only there for the reply
    run(cache, QString("INSERT OR IGNORE INTO kept.messages (%1, kept_at) SELECT %1, ? FROM main.messages WHERE id = %2").arg(columns, repliedTo), { now, id });
    run(cache, "UPDATE kept.messages SET context_only = 1 WHERE deleted <> ? AND context_only = 0", { static_cast<int>(MessageRepository::Deletion::Shown) });
    run(cache, QString("INSERT OR REPLACE INTO kept.attachments (%1) SELECT %1 FROM main.attachments WHERE message_id = ?").arg(columnList(cache, "attachments")), { id });
    run(cache, QString("INSERT OR REPLACE INTO kept.users (%1) SELECT %1 FROM main.users WHERE id IN (SELECT author_id FROM main.messages WHERE id = ? OR id = %2)").arg(columnList(cache, "users"), repliedTo), { id, id });
    txn.commit();
}

void removeAll(Core::Snowflake accountId)
{
    const QString connection = DatabaseManager::getCacheConnectionName(accountId);
    if (QSqlDatabase::contains(connection)) {
        const QSqlDatabase cache = QSqlDatabase::database(connection);
        if (isAttached(cache))
            run(cache, "DETACH DATABASE kept");
    }
    for (const char *suffix : { "", "-wal", "-shm" })
        QFile::remove(filePath(accountId) + suffix);
}

} // namespace DeletedMessages
} // namespace Storage
} // namespace Acheron
