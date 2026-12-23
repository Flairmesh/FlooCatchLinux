#pragma once

#include "AudioBackend.h"
#include "AuracastParser.h"

#include <QObject>
#include <QSerialPort>
#include <QSettings>
#include <QTimer>

class SerialSession : public QObject {
    Q_OBJECT

public:
    explicit SerialSession(QObject *parent = nullptr);
    ~SerialSession() override;

    QString connectedPort() const;
    QList<QString> availablePorts() const;
    QList<Broadcast> broadcasts() const;
    ReceiverState receiverState() const;
    QString audioStatus() const;
    bool isConnected() const;
    bool hasSelectedBroadcast() const;
    QString selectedBroadcastId() const;

public slots:
    void startMonitoring();
    void stopMonitoring();
    void prepareForTermination();
    void refreshPorts();
    void connectToPort(const QString &portName);
    void disconnectPort();
    void sendPresetQuerySync();
    void sendPresetScanStart();
    void sendPresetScanStop();
    void sendPresetSyncSelected();
    void sendPresetStopSync();
    void setSelectedBroadcast(const QString &broadcastId);
    void selectBroadcast(const QString &broadcastId);
    void submitPinCode(const QString &pin);
    void cancelPinEntry();

signals:
    void portsChanged();
    void connectionChanged();
    void broadcastsChanged();
    void stateChanged();
    void logLineAdded(const QString &line);
    void pinRequested(const PinPromptContext &context);
    void pinRequestCleared();
    void audioStatusChanged(const QString &status);

private slots:
    void onReadyRead();
    void onErrorOccurred(QSerialPort::SerialPortError error);
    void onMonitorTimeout();
    void onAutoScanTimeout();
    void onSelectionTimeout();

private:
    void resetParsedState();
    void appendLog(const QString &line);
    void sendLine(const QString &command);
    void sendRaw(const QString &text);
    QString prefixedCommand(const QString &command) const;
    void handleLine(const QString &text);
    void handleProtocolErrorIfNeeded(const QString &text);
    void updatePinPromptState(const QString &text);
    void updateAutoScanState();
    void startPendingSelectionSyncIfNeeded(bool delayed);
    void resolvePendingSyncIfNeeded(const QString &text);
    void syncAudioLoopState();
    void stopAudioLoop();
    bool shouldKeepAudioLoopRunning() const;
    bool shouldAutoScan() const;
    bool hasAnotherActiveBroadcast(const QString &broadcastId) const;
    bool isActiveBroadcast(const QString &broadcastId) const;
    void applySavedPins();
    QString savedPin(const QString &broadcastId) const;
    void savePin(const QString &broadcastId, const QString &pin);
    QList<QString> discoverPorts() const;
    QString preferredPort(const QList<QString> &ports) const;
    Broadcast *findBroadcast(const QString &broadcastId);
    const Broadcast *findBroadcast(const QString &broadcastId) const;

    QSerialPort m_serial;
    QTimer m_monitorTimer;
    QTimer m_autoScanTimer;
    QTimer m_selectionTimeoutTimer;
    AuracastParser m_parser;
    AudioBackend m_audioBackend;
    QSettings m_settings;
    QList<QString> m_availablePorts;
    QString m_connectedPort;
    QString m_selectedBroadcastId;
    QString m_receiveBuffer;
    int m_missingPortPolls = 0;
    QString m_pendingSelectedBroadcastId;
    QString m_pendingSyncCommandBroadcastId;
    QString m_lastCommand;
    QString m_pinPromptBroadcastId;
    QString m_pendingPinBroadcastId;
    QString m_pendingPin;
    BAStatus m_lastBAStatus;
    bool m_hasLastBAStatus = false;
    bool m_autoScanRequested = false;
    bool m_selectionSyncInFlight = false;
    bool m_scanRecoveryInFlight = false;
    bool m_startupSyncProbePending = false;
    bool m_lastQuerySyncWasIdle = false;
    int m_nextPinPromptId = 1;
};
