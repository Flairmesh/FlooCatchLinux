#pragma once

#include <QString>
#include <QMetaType>
#include <QUuid>

struct Broadcast {
    QUuid id = QUuid::createUuid();
    QString broadcastId;
    QString name;
    QString pin;
    bool isAnnouncement = false;
    bool encrypted = false;
    bool streaming = false;
    bool isSyncing = false;
};

enum class ReceiverState {
    Idle,
    Scanning,
    Syncing,
    Streaming,
    PinRequest,
    Unknown
};

struct BAStatus {
    int sourceId = 0;
    QString broadcastId;
    int paSync = 0;
    int encryptionState = 0;
    int bisSync = 0;

    bool hasBadCode() const { return encryptionState == 3; }
    bool needsPin() const {
        return sourceId != 0 && paSync == 2 &&
            (hasBadCode() || (encryptionState == 1 && bisSync == 0));
    }
};

struct PinPromptContext {
    int id = 0;
    QString broadcastId;
    QString broadcastName;
};

Q_DECLARE_METATYPE(Broadcast)
Q_DECLARE_METATYPE(BAStatus)
Q_DECLARE_METATYPE(PinPromptContext)
