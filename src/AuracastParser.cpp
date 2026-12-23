#include "AuracastParser.h"

#include <QStringList>

void AuracastParser::reset() {
    m_broadcasts.clear();
    m_receiverState = ReceiverState::Unknown;
    m_lastBAStatus = BAStatus{};
    m_hasLastBAStatus = false;
    m_lastBIValue = -1;
    m_lastLine.clear();
}

void AuracastParser::clearBroadcasts() {
    m_broadcasts.clear();
}

void AuracastParser::processLine(const QString &line) {
    m_lastLine = line;

    if (line.startsWith("BA=")) {
        processBA(line);
    } else if (line.startsWith("BI=")) {
        processBI(line);
    } else if (line.startsWith("LS=")) {
        m_receiverState = ReceiverState::Idle;
    }
}

const QList<Broadcast> &AuracastParser::broadcasts() const {
    return m_broadcasts;
}

QList<Broadcast> &AuracastParser::mutableBroadcasts() {
    return m_broadcasts;
}

ReceiverState AuracastParser::receiverState() const {
    return m_receiverState;
}

bool AuracastParser::hasLastBAStatus() const {
    return m_hasLastBAStatus;
}

BAStatus AuracastParser::lastBAStatus() const {
    return m_lastBAStatus;
}

QString AuracastParser::lastLine() const {
    return m_lastLine;
}

void AuracastParser::processBI(const QString &line) {
    const QString payload = line.mid(3);
    bool numericOk = false;
    const int value = payload.toInt(&numericOk);

    if (numericOk && payload.size() == 2) {
        m_lastBIValue = value;
        if (m_lastBIValue == 4) {
            if (!hasActiveSyncOrStream()) {
                m_receiverState = ReceiverState::Scanning;
            }
        } else if (m_lastBIValue == 5 || m_lastBIValue == 3 || m_lastBIValue == 0) {
            if (m_receiverState == ReceiverState::Scanning && !hasActiveSyncOrStream()) {
                m_receiverState = ReceiverState::Idle;
            }
        }
        return;
    }

    bool ok = false;
    const Broadcast broadcast = parseBI(line, &ok);
    if (!ok) {
        return;
    }

    mergeBroadcast(broadcast);
    if (!hasActiveSyncOrStream() &&
        (m_receiverState == ReceiverState::Unknown || m_receiverState == ReceiverState::Idle)) {
        m_receiverState = ReceiverState::Scanning;
    }
}

void AuracastParser::processBA(const QString &line) {
    const QString payload = line.mid(3);
    bool numericOk = false;
    const int value = payload.toInt(&numericOk);

    if (numericOk && payload.size() == 2 && value == 0) {
        m_hasLastBAStatus = false;
        clearStreamingFlags();
        m_receiverState = ReceiverState::Idle;
        return;
    }

    bool ok = false;
    const BAStatus status = parseBA(line, &ok);
    if (!ok) {
        return;
    }

    m_lastBAStatus = status;
    m_hasLastBAStatus = true;

    ensureBroadcastExists(status.broadcastId);

    if (status.sourceId == 0) {
        clearStreamingFlags();
        m_receiverState = ReceiverState::Idle;
        return;
    }

    if (status.paSync != 2) {
        clearStreamingFlags();
        m_receiverState = ReceiverState::Idle;
        return;
    }

    if (status.needsPin()) {
        markSyncing(status.broadcastId, true);
        m_receiverState = ReceiverState::PinRequest;
        return;
    }

    if (status.encryptionState == 0 && status.bisSync != 0) {
        markStreaming(status.broadcastId, false);
        m_receiverState = ReceiverState::Streaming;
        return;
    }

    if (status.encryptionState == 2 && status.bisSync != 0) {
        markStreaming(status.broadcastId, true);
        m_receiverState = ReceiverState::Streaming;
        return;
    }

    markSyncing(status.broadcastId, status.encryptionState > 0);
    m_receiverState = ReceiverState::Syncing;
}

Broadcast AuracastParser::parseBI(const QString &line, bool *ok) const {
    const QString payload = line.mid(3);
    const QStringList parts = payload.split(",", Qt::KeepEmptyParts);
    if (parts.size() < 5) {
        *ok = false;
        return {};
    }

    bool hexOk = false;
    const int scanFlag = parts.at(0).toInt(&hexOk, 16);
    if (!hexOk) {
        *ok = false;
        return {};
    }

    Broadcast broadcast;
    broadcast.broadcastId = parts.at(3);
    broadcast.name = parts.mid(4).join(",");
    broadcast.isAnnouncement = (scanFlag & 0xC0) != 0;
    *ok = true;
    return broadcast;
}

BAStatus AuracastParser::parseBA(const QString &line, bool *ok) const {
    const QString payload = line.mid(3);
    const QStringList parts = payload.split(",", Qt::KeepEmptyParts);
    if (parts.size() != 5) {
        *ok = false;
        return {};
    }

    BAStatus status;
    status.sourceId = parts.at(0).toInt();
    status.broadcastId = parts.at(1);
    status.paSync = parts.at(2).toInt();
    status.encryptionState = parts.at(3).toInt();
    status.bisSync = parts.at(4).toInt();
    *ok = true;
    return status;
}

void AuracastParser::mergeBroadcast(const Broadcast &broadcast) {
    for (Broadcast &existing : m_broadcasts) {
        if (existing.broadcastId == broadcast.broadcastId) {
            existing.name = broadcast.name.isEmpty() ? existing.name : broadcast.name;
            existing.isAnnouncement = broadcast.isAnnouncement;
            return;
        }
    }

    m_broadcasts.append(broadcast);
}

void AuracastParser::ensureBroadcastExists(const QString &broadcastId) {
    for (const Broadcast &broadcast : m_broadcasts) {
        if (broadcast.broadcastId == broadcastId) {
            return;
        }
    }

    Broadcast broadcast;
    broadcast.broadcastId = broadcastId;
    m_broadcasts.append(broadcast);
}

void AuracastParser::clearStreamingFlags() {
    for (Broadcast &broadcast : m_broadcasts) {
        broadcast.streaming = false;
        broadcast.isSyncing = false;
    }
}

void AuracastParser::markSyncing(const QString &broadcastId, bool encrypted) {
    for (Broadcast &broadcast : m_broadcasts) {
        broadcast.streaming = false;
        broadcast.isSyncing = (broadcast.broadcastId == broadcastId);
        if (broadcast.broadcastId == broadcastId) {
            broadcast.encrypted = encrypted;
        }
    }
}

void AuracastParser::markStreaming(const QString &broadcastId, bool encrypted) {
    for (Broadcast &broadcast : m_broadcasts) {
        broadcast.streaming = (broadcast.broadcastId == broadcastId);
        broadcast.isSyncing = false;
        if (broadcast.broadcastId == broadcastId) {
            broadcast.encrypted = encrypted;
        }
    }
}

bool AuracastParser::hasActiveSyncOrStream() const {
    return m_hasLastBAStatus && m_lastBAStatus.paSync == 2;
}
