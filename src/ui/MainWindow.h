#pragma once

#include <QMainWindow>
#include <QSplitter>
#include <QToolBar>
#include <QStatusBar>
#include <QAction>
#include <QComboBox>
#include <QLineEdit>
#include <QPushButton>
#include <QCheckBox>
#include <QWidget>
#include <QHBoxLayout>
#include <QTimer>
#include <QList>
#include <QSet>
#include <QDateTime>
#include "models/Conversation.h"
#include "api/LocalCache.h"


class ConversationSyncManager;
class QLabel;

struct DriveFile;
class AuthManager;
class DriveApi;
class CopilotApi;
class ConversationModel;
class ConversationListPane;
class PromptListPane;
class ResponsePane;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

protected:
    bool event(QEvent *event) override;

private slots:
    void onSignIn();
    void onSignOut();
    void onFolderFound(const QString &folderId);
    void onConversationsLoaded(const QList<DriveFile> &files);
    void onConversationSelected(int index);
    void onPromptSelected(int pairIndex);
    void onToggleThoughts(bool visible);
    void onToggleAttachments(bool checked);
    void onSortChanged(int index);
    void onBackendChanged(int index);
    void onSendPrompt();
    void onSearchInputChanged();
    void onCopilotConnected(const QString &modelName);
    void onCopilotResponse(const QString &content, const QString &conversationId);
    void onCopilotError(const QString &error);

private:
    void setupUi();
    void setupToolbar();
    void setupMenuBar();
    void setupStatusBar();
    void loadConversation(const QString &fileId, const QString &fileName);
    void switchToGoogleBackend();
    void switchToCopilotBackend();
    void addCopilotMessage(const QString &role, const QString &text);
    int indexForFileId() const;
    void ensureConversationInPane(const QString &fileId);
    void addCachedConversation(const DriveFile &file);

    // Background sync scheduling
    void requestSync(bool userInitiated);
    void setSyncInterval(int seconds);
    void updateSyncStatus(const QString &text, const QString &tooltip = QString());

    AuthManager *m_auth;
    DriveApi *m_drive;
    CopilotApi *m_copilot;
    ConversationModel *m_convModel;
    LocalCache m_cache;

    ConversationListPane *m_convPane;
    PromptListPane *m_promptPane;
    ResponsePane *m_responsePane;

    QSplitter *m_mainSplitter;
    QSplitter *m_leftSplitter;
    QToolBar *m_toolbar;

    QAction *m_signInAction;
    QAction *m_signOutAction;
    QAction *m_toggleThoughts;
    QComboBox *m_sortCombo;
    QComboBox *m_backendCombo;
    QLineEdit *m_searchInput;
    QCheckBox *m_includeAttachmentsCheck;
    QCheckBox *m_showAttachmentsCheck = nullptr;
    QTimer *m_searchTimer;
    QTimer *m_syncTimer;
    QLabel *m_syncStatusLabel = nullptr;
    int m_syncIntervalSeconds = 60;
    QDateTime m_lastSyncRequest;
    bool m_initialListLoaded = false;

    QWidget *m_chatBar;
    QLineEdit *m_chatInput;
    QPushButton *m_sendButton;

    QString m_currentFolderId;
    QList<DriveFile> m_conversationFiles;
    QString m_selectedFileId;
    QString m_activeSearchTerm;

    // Local (Copilot) conversation state
    QList<Conversation> m_localConversations;
    int m_currentLocalConvIndex = -1;
    QString m_currentConversationId;
    bool m_waitingForResponse = false;
    QSet<QString> m_matchingFileIds; // Track IDs that pass the current search filter
    ConversationSyncManager *m_syncMgr;
};