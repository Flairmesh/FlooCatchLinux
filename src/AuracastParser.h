#pragma once

#include "ReceiverModels.h"

#include <QList>
#include <QString>

class AuracastParser {
public:
    void reset();
    void clearBroadcasts();
    void processLine(const QString &line);

    const QList<Broadcast> &broadcasts() const;
    QList<Broadcast> &mutableBroadcasts();
    ReceiverState receiverState() const;
    bool hasLastBAStatus() const;
    BAStatus lastBAStatus() const;
    QString lastLine() const;

private:
    void processBI(const QString &line);
    void processBA(const QString &line);
    Broadcast parseBI(const QString &line, bool *ok) const;
    BAStatus parseBA(const QString &line, bool *ok) const;
    void mergeBroadcast(const Broadcast &broadcast);
    void ensureBroadcastExists(const QString &broadcastId);
    void clearStreamingFlags();
    void markSyncing(const QString &broadcastId, bool encrypted);
    void markStreaming(const QString &broadcastId, bool encrypted);
    bool hasActiveSyncOrStream() const;

    QList<Broadcast> m_broadcasts;
    ReceiverState m_receiverState = ReceiverState::Unknown;
    BAStatus m_lastBAStatus;
    bool m_hasLastBAStatus = false;
    int m_lastBIValue = -1;
    QString m_lastLine;
};
