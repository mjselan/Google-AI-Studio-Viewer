#pragma once

#include <QString>
#include <QDateTime>
#include <QJsonObject>
#include <QSqlDatabase>
#include <QSet>
#include <QHash>

// Lightweight per-conversation metadata stored alongside the cached JSON.
// Lets startup render the conversation list without parsing every JSON blob.
struct CachedConversationInfo
{
    QString fileId;
    QString fileName;
    QDateTime modifiedTime;
    QString model;
    int messageCount = -1; // -1 = legacy row, metadata not yet backfilled
    QDateTime lastMessageTime;

    bool hasMetadata() const { return messageCount >= 0; }
};

class LocalCache
{
public:
    LocalCache();
    ~LocalCache();

    void init();
    void saveConversation(const QString &fileId, const QString &fileName,
                          const QDateTime &modTime, const QJsonObject &data,
                          const QString &model = QString(), int messageCount = -1,
                          const QDateTime &lastMessageTime = QDateTime());
    QJsonObject loadConversation(const QString &fileId);
    QDateTime getModifiedTime(const QString &fileId);
    QHash<QString, QDateTime> getAllModifiedTimes();
    CachedConversationInfo getConversationInfo(const QString &fileId);
    void updateConversationMetadata(const QString &fileId, const QString &model,
                                    int messageCount, const QDateTime &lastMessageTime);
    QSet<QString> getAllCachedFileIds();
    void deleteConversation(const QString &fileId);

    // --- Search methods ---
    QSet<QString> searchContent(const QString &term);
    QSet<QString> findConversationsByAttachmentId(const QString &attachmentId);

private:
    bool m_initialized = false;
    QSqlDatabase m_db;
};