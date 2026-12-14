#include "LocalCache.h"
#include "app/Logger.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QStandardPaths>
#include <QDir>
#include <QJsonDocument>

LocalCache::LocalCache() {}
LocalCache::~LocalCache() {}

void LocalCache::init()
{
    if (m_initialized)
        return;

    QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dataDir);
    QString dbPath = dataDir + "/viewer_cache.db";

    static const QString connectionName = QStringLiteral("ViewerCacheConnection");
    if (QSqlDatabase::contains(connectionName))
    {
        QSqlDatabase existing = QSqlDatabase::database(connectionName, false);
        if (!existing.isOpen())
            QSqlDatabase::removeDatabase(connectionName);
    }
    m_db = QSqlDatabase::addDatabase("QSQLITE", connectionName);
    m_db.setDatabaseName(dbPath);

    if (!m_db.open())
    {
        Logger::instance().error("Failed to open SQLite database: " + m_db.lastError().text());
        return;
    }

    QSqlQuery query(m_db);
    if (!query.exec(
            "CREATE TABLE IF NOT EXISTS conversations ("
            "file_id TEXT PRIMARY KEY, "
            "file_name TEXT, "
            "modified_time TEXT, "
            "json_data TEXT)"))
    {
        Logger::instance().error("Failed to create table in cache: " + query.lastError().text());
        return;
    }

    // Metadata columns for fast startup rendering (rows written before this
    // migration have NULL here and are backfilled on first load).
    QStringList columns;
    {
        QSqlQuery pragma("PRAGMA table_info(conversations)", m_db);
        while (pragma.next())
            columns << pragma.value(1).toString();
    }
    const QList<QPair<QString, QString>> newColumns = {
        {"model", "ALTER TABLE conversations ADD COLUMN model TEXT"},
        {"message_count", "ALTER TABLE conversations ADD COLUMN message_count INTEGER"},
        {"last_message_time", "ALTER TABLE conversations ADD COLUMN last_message_time TEXT"}};
    for (const auto &col : newColumns)
    {
        if (!columns.contains(col.first))
            query.exec(col.second);
    }

    m_initialized = true;
}

void LocalCache::saveConversation(const QString &fileId, const QString &fileName,
                                  const QDateTime &modTime, const QJsonObject &data,
                                  const QString &model, int messageCount,
                                  const QDateTime &lastMessageTime)
{
    if (!m_initialized)
        return;

    QSqlQuery query(m_db);
    query.prepare(
        "INSERT OR REPLACE INTO conversations "
        "(file_id, file_name, modified_time, json_data, model, message_count, last_message_time) "
        "VALUES (:fid, :fname, :mtime, :jdata, :model, :mcnt, :lmt)");
    query.bindValue(":fid", fileId);
    query.bindValue(":fname", fileName);
    query.bindValue(":mtime", modTime.isValid() ? modTime.toString(Qt::ISODate) : QString());
    query.bindValue(":jdata", QString(QJsonDocument(data).toJson(QJsonDocument::Compact)));
    query.bindValue(":model", model);
    query.bindValue(":mcnt", messageCount >= 0 ? QVariant(messageCount) : QVariant());
    query.bindValue(":lmt", lastMessageTime.isValid() ? QVariant(lastMessageTime.toString(Qt::ISODate))
                                                     : QVariant());

    if (!query.exec())
    {
        Logger::instance().error(
            QString("Cache save failed for '%1': %2").arg(fileId, query.lastError().text()));
    }
}

QJsonObject LocalCache::loadConversation(const QString &fileId)
{
    if (!m_initialized)
        return {};

    QSqlQuery query(m_db);
    query.prepare("SELECT json_data FROM conversations WHERE file_id = :fid");
    query.bindValue(":fid", fileId);

    if (!query.exec() || !query.next())
        return {};

    QJsonDocument doc = QJsonDocument::fromJson(query.value(0).toByteArray());
    return doc.object();
}

QDateTime LocalCache::getModifiedTime(const QString &fileId)
{
    if (!m_initialized)
        return {};

    QSqlQuery query(m_db);
    query.prepare("SELECT modified_time FROM conversations WHERE file_id = :fid");
    query.bindValue(":fid", fileId);

    if (!query.exec() || !query.next())
        return {};

    return QDateTime::fromString(query.value(0).toString(), Qt::ISODate);
}

QHash<QString, QDateTime> LocalCache::getAllModifiedTimes()
{
    QHash<QString, QDateTime> times;
    if (!m_initialized)
        return times;

    QSqlQuery query("SELECT file_id, modified_time FROM conversations", m_db);
    while (query.next())
    {
        times.insert(query.value(0).toString(),
                     QDateTime::fromString(query.value(1).toString(), Qt::ISODate));
    }
    return times;
}

CachedConversationInfo LocalCache::getConversationInfo(const QString &fileId)
{
    CachedConversationInfo info;
    if (!m_initialized)
        return info;

    QSqlQuery query(m_db);
    query.prepare("SELECT file_id, file_name, modified_time, model, message_count, "
                  "last_message_time FROM conversations WHERE file_id = :fid");
    query.bindValue(":fid", fileId);
    if (!query.exec() || !query.next())
        return info;

    info.fileId = query.value(0).toString();
    info.fileName = query.value(1).toString();
    info.modifiedTime = QDateTime::fromString(query.value(2).toString(), Qt::ISODate);
    info.model = query.value(3).toString();
    info.messageCount = query.value(4).isNull() ? -1 : query.value(4).toInt();
    info.lastMessageTime = QDateTime::fromString(query.value(5).toString(), Qt::ISODate);
    return info;
}

void LocalCache::updateConversationMetadata(const QString &fileId, const QString &model,
                                            int messageCount, const QDateTime &lastMessageTime)
{
    if (!m_initialized)
        return;

    QSqlQuery query(m_db);
    query.prepare("UPDATE conversations SET model = :model, message_count = :mcnt, "
                  "last_message_time = :lmt WHERE file_id = :fid");
    query.bindValue(":model", model);
    query.bindValue(":mcnt", messageCount);
    query.bindValue(":lmt", lastMessageTime.isValid() ? QVariant(lastMessageTime.toString(Qt::ISODate))
                                                      : QVariant());
    query.bindValue(":fid", fileId);
    query.exec();
}

QSet<QString> LocalCache::getAllCachedFileIds()
{
    QSet<QString> ids;
    if (!m_initialized) return ids;

    QSqlQuery query("SELECT file_id FROM conversations", m_db);
    while (query.next()) {
        ids.insert(query.value(0).toString());
    }
    return ids;
}

void LocalCache::deleteConversation(const QString &fileId)
{
    if (!m_initialized) return;

    QSqlQuery query(m_db);
    query.prepare("DELETE FROM conversations WHERE file_id = :fid");
    query.bindValue(":fid", fileId);
    query.exec();
}

QSet<QString> LocalCache::searchContent(const QString &term)
{
    QSet<QString> matches;
    if (!m_initialized || term.trimmed().isEmpty())
        return matches;

    QSqlQuery q(m_db);
    // Searches both conversation title and full message JSON (prompts, answers, thoughts)
    q.prepare("SELECT file_id FROM conversations WHERE file_name LIKE :term OR json_data LIKE :term");
    q.bindValue(":term", "%" + term + "%");

    if (q.exec())
    {
        while (q.next())
        {
            matches.insert(q.value(0).toString());
        }
    }
    else
    {
        Logger::instance().error("LocalCache::searchContent failed: " + q.lastError().text());
    }
    return matches;
}

QSet<QString> LocalCache::findConversationsByAttachmentId(const QString &attachmentId)
{
    QSet<QString> matches;
    if (!m_initialized || attachmentId.trimmed().isEmpty())
        return matches;

    QSqlQuery q(m_db);
    // Finds any conversation whose JSON references this attachment ID
    q.prepare("SELECT file_id FROM conversations WHERE json_data LIKE :attId");
    q.bindValue(":attId", "%" + attachmentId + "%");

    if (q.exec())
    {
        while (q.next())
        {
            matches.insert(q.value(0).toString());
        }
    }
    else
    {
        Logger::instance().error("LocalCache::findConversationsByAttachmentId failed: " + q.lastError().text());
    }
    return matches;
}