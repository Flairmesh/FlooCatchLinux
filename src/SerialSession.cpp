#include "SerialSession.h"

#include <QDateTime>
#include <QSerialPortInfo>
#include <QThread>

SerialSession::SerialSession(QObject *parent)
    : QObject(parent)
    , m_settings("Flairmesh", "FlooCatchLinux") {
    m_serial.setBaudRate(QSerialPort::Baud115200);
    connect(&m_serial, &QSerialPort::readyRead, this, &SerialSession::onReadyRead);
    connect(&m_serial, &QSerialPort::errorOccurred, this, &SerialSession::onErrorOccurred);

    connect(&m_monitorTimer, &QTimer::timeout, this, &SerialSession::onMonitorTimeout);
    m_monitorTimer.setInterval(1000);

    connect(&m_autoScanTimer, &QTimer::timeout, this, &SerialSession::onAutoScanTimeout);
    m_autoScanTimer.setSingleShot(true);

    connect(&m_selectionTimeoutTimer, &QTimer::timeout, this, &SerialSession::onSelectionTimeout);
    m_selectionTimeoutTimer.setSingleShot(true);

    connect(&m_audioBackend, &AudioBackend::logLine, this, &SerialSession::appendLog);
    connect(&m_audioBackend, &AudioBackend::statusChanged, this, &SerialSession::audioStatusChanged);
}

SerialSession::~SerialSession() {
    stopMonitoring();
    prepareForTermination();
    stopAudioLoop();
}

QString SerialSession::connectedPort() const {
    return m_connectedPort;
}

QList<QString> SerialSession::availablePorts() const {
    return m_availablePorts;
}

QList<Broadcast> SerialSession::broadcasts() const {
    return m_parser.broadcasts();
}

ReceiverState SerialSession::receiverState() const {
    return m_parser.receiverState();
}

QString SerialSession::audioStatus() const {
    return m_audioBackend.statusText();
}

bool SerialSession::isConnected() const {
    return !m_connectedPort.isEmpty();
}

bool SerialSession::hasSelectedBroadcast() const {
    return !m_selectedBroadcastId.isEmpty();
}

QString SerialSession::selectedBroadcastId() const {
    return m_selectedBroadcastId;
}

void SerialSession::startMonitoring() {
    if (!m_monitorTimer.isActive()) {
        m_monitorTimer.start();
    }
    refreshPorts();
}

void SerialSession::stopMonitoring() {
    m_monitorTimer.stop();
    m_autoScanTimer.stop();
}

void SerialSession::prepareForTermination() {
    stopMonitoring();
    m_autoScanTimer.stop();
    m_selectionTimeoutTimer.stop();

    const bool needsStopScan = (m_parser.receiverState() == ReceiverState::Scanning);
    const bool needsStopSync =
        m_connectedPort.isEmpty() ? false :
        (m_hasLastBAStatus && (m_lastBAStatus.paSync != 0 || m_lastBAStatus.bisSync != 0)) ||
        m_parser.receiverState() == ReceiverState::Streaming ||
        m_parser.receiverState() == ReceiverState::Syncing ||
        m_parser.receiverState() == ReceiverState::PinRequest;

    if (needsStopScan) {
        appendLog("App quitting: stopping scan");
    }
    if (needsStopSync) {
        appendLog("App quitting: stopping stream and sync");
    }

    stopAudioLoop();

    if (m_serial.isOpen()) {
        auto writeAndDrain = [this](const QString &command) {
            const QByteArray payload = (prefixedCommand(command) + "\r\n").toUtf8();
            if (m_serial.write(payload) >= 0) {
                m_serial.waitForBytesWritten(500);
                appendLog(QString("TX: %1").arg(QString::fromUtf8(payload).trimmed()));
            }
        };

        if (needsStopScan) {
            writeAndDrain("BI=00");
            QThread::msleep(200);
        }
        if (needsStopSync) {
            writeAndDrain("BA=00");
            QThread::msleep(300);
        }
    }

    disconnectPort();
}

void SerialSession::refreshPorts() {
    const QList<QString> ports = discoverPorts();
    if (ports != m_availablePorts) {
        m_availablePorts = ports;
        emit portsChanged();
        appendLog(QString("Discovered %1 candidate serial ports").arg(m_availablePorts.size()));
    }

    if (!m_connectedPort.isEmpty()) {
        if (!m_availablePorts.contains(m_connectedPort)) {
            ++m_missingPortPolls;
            if (m_missingPortPolls == 1) {
                appendLog(QString("Matched port temporarily missing: %1").arg(m_connectedPort));
            }
            if (m_missingPortPolls >= 3) {
                appendLog(QString("Matched port disappeared: %1").arg(m_connectedPort));
                disconnectPort();
                m_missingPortPolls = 0;
            }
        } else {
            m_missingPortPolls = 0;
        }
    }

    if (m_connectedPort.isEmpty()) {
        const QString preferred = preferredPort(m_availablePorts);
        if (!preferred.isEmpty()) {
            connectToPort(preferred);
        }
    }

    if (shouldKeepAudioLoopRunning()) {
        m_audioBackend.refreshOutputRouteIfNeeded();
    }
}

void SerialSession::connectToPort(const QString &portName) {
    if (portName.isEmpty() || m_connectedPort == portName) {
        return;
    }

    disconnectPort();

    m_serial.setPortName(portName);
    if (!m_serial.open(QIODevice::ReadWrite)) {
        appendLog(QString("Failed to open %1: %2").arg(portName, m_serial.errorString()));
        return;
    }

    m_connectedPort = portName;
    m_missingPortPolls = 0;
    appendLog(QString("Connected to %1 @ 115200 baud").arg(portName));
    emit connectionChanged();
    m_startupSyncProbePending = true;
    sendPresetQuerySync();
}

void SerialSession::disconnectPort() {
    if (m_serial.isOpen()) {
        m_serial.close();
    }
    if (!m_connectedPort.isEmpty()) {
        appendLog(QString("Disconnected from %1").arg(m_connectedPort));
    }
    m_connectedPort.clear();
    m_missingPortPolls = 0;
    m_startupSyncProbePending = false;
    emit connectionChanged();
    resetParsedState();
}

void SerialSession::sendPresetQuerySync() {
    sendLine("BA");
}

void SerialSession::sendPresetScanStart() {
    m_autoScanRequested = true;
    m_parser.clearBroadcasts();
    applySavedPins();
    emit broadcastsChanged();
    sendLine("BI");
}

void SerialSession::sendPresetScanStop() {
    m_autoScanRequested = false;
    sendLine("BI=00");
}

void SerialSession::sendPresetSyncSelected() {
    if (!m_selectedBroadcastId.isEmpty()) {
        selectBroadcast(m_selectedBroadcastId);
    }
}

void SerialSession::setSelectedBroadcast(const QString &broadcastId) {
    if (broadcastId.isEmpty()) {
        return;
    }
    if (m_selectedBroadcastId == broadcastId) {
        return;
    }
    m_selectedBroadcastId = broadcastId;
    emit broadcastsChanged();
}

void SerialSession::sendPresetStopSync() {
    m_autoScanRequested = false;
    sendLine("BA=00");
}

void SerialSession::selectBroadcast(const QString &broadcastId) {
    if (broadcastId.isEmpty()) {
        return;
    }

    m_selectedBroadcastId = broadcastId;
    emit broadcastsChanged();
    m_autoScanRequested = false;

    if (isActiveBroadcast(broadcastId)) {
        m_pendingSelectedBroadcastId.clear();
        m_selectionSyncInFlight = false;
        sendPresetStopSync();
        updateAutoScanState();
        return;
    }

    m_selectionSyncInFlight = true;
    m_pendingSelectedBroadcastId = broadcastId;

    if (hasAnotherActiveBroadcast(broadcastId)) {
        sendPresetStopSync();
        return;
    }

    if (m_parser.receiverState() == ReceiverState::Scanning) {
        sendPresetScanStop();
        return;
    }

    startPendingSelectionSyncIfNeeded(false);
}

void SerialSession::submitPinCode(const QString &pin) {
    const QString trimmed = pin.trimmed();
    if (trimmed.isEmpty() || m_pinPromptBroadcastId.isEmpty()) {
        return;
    }

    m_pendingPinBroadcastId = m_pinPromptBroadcastId;
    m_pendingPin = trimmed;
    m_pinPromptBroadcastId.clear();
    sendLine(QString("BE=01,%1").arg(trimmed));
}

void SerialSession::cancelPinEntry() {
    sendPresetStopSync();
}

void SerialSession::onReadyRead() {
    m_receiveBuffer.append(QString::fromUtf8(m_serial.readAll()));
    m_receiveBuffer.replace("\r\n", "\n");

    while (true) {
        const int newlineIndex = m_receiveBuffer.indexOf('\n');
        const int carriageIndex = m_receiveBuffer.indexOf('\r');
        int splitIndex = -1;
        if (newlineIndex >= 0 && carriageIndex >= 0) {
            splitIndex = qMin(newlineIndex, carriageIndex);
        } else {
            splitIndex = qMax(newlineIndex, carriageIndex);
        }

        if (splitIndex < 0) {
            break;
        }

        const QString line = m_receiveBuffer.left(splitIndex).trimmed();
        m_receiveBuffer.remove(0, splitIndex + 1);
        if (!line.isEmpty()) {
            handleLine(line);
        }
    }
}

void SerialSession::onErrorOccurred(QSerialPort::SerialPortError error) {
    if (error == QSerialPort::ResourceError) {
        appendLog(QString("Serial resource error: %1").arg(m_serial.errorString()));
        disconnectPort();
    }
}

void SerialSession::onMonitorTimeout() {
    refreshPorts();
}

void SerialSession::onAutoScanTimeout() {
    if (!shouldAutoScan()) {
        m_autoScanRequested = false;
        return;
    }
    m_autoScanRequested = true;
    m_parser.clearBroadcasts();
    applySavedPins();
    emit broadcastsChanged();
    sendLine("BI");
}

void SerialSession::onSelectionTimeout() {
    m_pendingSyncCommandBroadcastId.clear();
    m_selectionSyncInFlight = false;
    updateAutoScanState();
}

void SerialSession::resetParsedState() {
    m_parser.reset();
    m_selectedBroadcastId.clear();
    m_pendingSelectedBroadcastId.clear();
    m_pendingSyncCommandBroadcastId.clear();
    m_lastCommand.clear();
    m_hasLastBAStatus = false;
    m_autoScanRequested = false;
    m_selectionSyncInFlight = false;
    m_scanRecoveryInFlight = false;
    m_autoScanTimer.stop();
    m_selectionTimeoutTimer.stop();
    m_lastQuerySyncWasIdle = false;
    m_pinPromptBroadcastId.clear();
    m_pendingPinBroadcastId.clear();
    m_pendingPin.clear();
    emit pinRequestCleared();
    stopAudioLoop();
    emit stateChanged();
    emit broadcastsChanged();
}

void SerialSession::appendLog(const QString &line) {
    const QString stamp = QDateTime::currentDateTime().toString("HH:mm:ss");
    emit logLineAdded(QString("[%1] %2").arg(stamp, line));
}

void SerialSession::sendLine(const QString &command) {
    sendRaw(prefixedCommand(command) + "\r\n");
    m_lastCommand = command;
}

void SerialSession::sendRaw(const QString &text) {
    if (!m_serial.isOpen()) {
        appendLog("Cannot send while disconnected");
        return;
    }
    const qint64 written = m_serial.write(text.toUtf8());
    if (written < 0) {
        appendLog(QString("Write failed: %1").arg(m_serial.errorString()));
        return;
    }
    appendLog(QString("TX: %1").arg(text.trimmed()));
}

QString SerialSession::prefixedCommand(const QString &command) const {
    if (command.startsWith("BC:")) {
        return command;
    }
    return "BC:" + command;
}

void SerialSession::handleLine(const QString &text) {
    appendLog(QString("RX: %1").arg(text));
    if (text == "BI=05" || text == "BI=03") {
        m_autoScanRequested = false;
        if (text == "BI=05" && m_lastCommand == "BI=00" && m_scanRecoveryInFlight) {
            appendLog("Receiver reported scan stop complete. Restarting scan.");
            QTimer::singleShot(150, this, [this]() {
                sendPresetScanStart();
                m_scanRecoveryInFlight = false;
                m_lastQuerySyncWasIdle = false;
            });
        }
    }

    handleProtocolErrorIfNeeded(text);
    m_parser.processLine(text);
    applySavedPins();

    m_hasLastBAStatus = m_parser.hasLastBAStatus();
    if (m_hasLastBAStatus) {
        m_lastBAStatus = m_parser.lastBAStatus();
    }

    if (m_lastCommand == "BA" && text.startsWith("BA=")) {
        m_lastQuerySyncWasIdle = (text == "BA=00");
    }

    if (m_startupSyncProbePending && text.startsWith("BA=")) {
        m_startupSyncProbePending = false;
        const bool startupBusy =
            m_hasLastBAStatus &&
            (m_lastBAStatus.paSync != 0 || m_lastBAStatus.bisSync != 0 ||
             m_parser.receiverState() == ReceiverState::Streaming ||
             m_parser.receiverState() == ReceiverState::Syncing ||
             m_parser.receiverState() == ReceiverState::PinRequest);
        if (startupBusy) {
            appendLog("Receiver started in synced state. Stopping sync before scanning.");
            sendPresetStopSync();
            emit stateChanged();
            emit broadcastsChanged();
            return;
        }
    }

    if (!m_selectedBroadcastId.isEmpty() && !findBroadcast(m_selectedBroadcastId)) {
        m_selectedBroadcastId.clear();
    }

    resolvePendingSyncIfNeeded(text);
    if (!m_pendingSelectedBroadcastId.isEmpty()) {
        const bool delayed = text == "BI=05" ||
            (text.startsWith("BA=") && m_parser.receiverState() == ReceiverState::Idle);
        if (m_parser.receiverState() != ReceiverState::Scanning) {
            startPendingSelectionSyncIfNeeded(delayed);
        }
    }
    updatePinPromptState(text);
    syncAudioLoopState();
    updateAutoScanState();

    emit stateChanged();
    emit broadcastsChanged();
}

void SerialSession::handleProtocolErrorIfNeeded(const QString &text) {
    if (text == "ER=01" && m_lastCommand == "BI" && !m_scanRecoveryInFlight) {
        if (m_lastQuerySyncWasIdle) {
            appendLog("Receiver rejected scan start after idle sync query. Stopping current scan first.");
            m_scanRecoveryInFlight = true;
            sendPresetScanStop();
        } else {
            appendLog("Receiver rejected scan start while busy. Stopping current sync first.");
            sendPresetStopSync();
        }
        return;
    }

    if (text == "ER=01" && m_lastCommand == "BI=00" && m_scanRecoveryInFlight) {
        appendLog("Receiver acknowledged scan stop. Restarting scan.");
        QTimer::singleShot(150, this, [this]() {
            sendPresetScanStart();
            m_scanRecoveryInFlight = false;
            m_lastQuerySyncWasIdle = false;
        });
    }
}

void SerialSession::updatePinPromptState(const QString &text) {
    const bool pinCommandRejected = text.startsWith("ER=") && m_lastCommand.startsWith("BE=01,");
    if (!text.startsWith("BA=") && !pinCommandRejected) {
        return;
    }

    const BAStatus status = m_lastBAStatus;
    const bool needsPin = m_hasLastBAStatus && status.needsPin();
    if (!needsPin) {
        const bool streaming = m_parser.receiverState() == ReceiverState::Streaming;
        if (m_hasLastBAStatus && streaming && status.encryptionState == 2 &&
            status.broadcastId == m_pendingPinBroadcastId && !m_pendingPin.isEmpty()) {
            savePin(status.broadcastId, m_pendingPin);
        }
        if (!m_hasLastBAStatus || status.sourceId == 0 || status.paSync == 0 || streaming) {
            m_pinPromptBroadcastId.clear();
            m_pendingPinBroadcastId.clear();
            m_pendingPin.clear();
            emit pinRequestCleared();
        }
        return;
    }

    if (m_pinPromptBroadcastId == status.broadcastId) {
        return;
    }

    // Another PIN request after submission means the receiver still needs a code.
    const bool retry = m_pendingPinBroadcastId == status.broadcastId;
    const QString saved = savedPin(status.broadcastId);
    if (retry && !saved.isEmpty() && saved == m_pendingPin) {
        m_settings.remove(QString("pins/%1").arg(status.broadcastId));
        applySavedPins();
    }
    if (!retry && !status.hasBadCode() && !saved.isEmpty()) {
        m_pendingPinBroadcastId = status.broadcastId;
        m_pendingPin = saved;
        appendLog(QString("Using saved PIN for broadcast %1").arg(status.broadcastId));
        sendLine(QString("BE=01,%1").arg(saved));
        return;
    }

    m_pendingPinBroadcastId.clear();
    m_pendingPin.clear();
    m_pinPromptBroadcastId = status.broadcastId;

    PinPromptContext context;
    context.id = m_nextPinPromptId++;
    context.broadcastId = status.broadcastId;
    if (const Broadcast *broadcast = findBroadcast(status.broadcastId)) {
        context.broadcastName = broadcast->name.isEmpty() ? status.broadcastId : broadcast->name;
    } else {
        context.broadcastName = status.broadcastId;
    }

    m_selectedBroadcastId = status.broadcastId;
    emit pinRequested(context);
}

void SerialSession::updateAutoScanState() {
    if (!shouldAutoScan()) {
        m_autoScanTimer.stop();
        m_autoScanRequested = false;
        return;
    }

    if (m_parser.receiverState() == ReceiverState::Scanning) {
        m_autoScanTimer.stop();
        m_autoScanRequested = true;
        return;
    }

    if (m_autoScanRequested || m_autoScanTimer.isActive()) {
        return;
    }

    m_autoScanTimer.start(300);
}

void SerialSession::startPendingSelectionSyncIfNeeded(bool delayed) {
    if (m_pendingSelectedBroadcastId.isEmpty()) {
        return;
    }

    const QString broadcastId = m_pendingSelectedBroadcastId;
    m_pendingSelectedBroadcastId.clear();
    m_pendingSyncCommandBroadcastId = broadcastId;
    m_selectionTimeoutTimer.start(8000);

    auto sendSync = [this, broadcastId]() {
        sendLine(QString("BA=%1").arg(broadcastId));
    };

    if (delayed) {
        QTimer::singleShot(350, this, sendSync);
    } else {
        sendSync();
    }
}

void SerialSession::resolvePendingSyncIfNeeded(const QString &text) {
    if (m_pendingSyncCommandBroadcastId.isEmpty() || !text.startsWith("BA=")) {
        return;
    }

    bool resolved = false;
    if (m_hasLastBAStatus) {
        resolved = m_lastBAStatus.broadcastId == m_pendingSyncCommandBroadcastId;
    } else {
        resolved = text == "BA=00";
    }

    if (!resolved) {
        return;
    }

    m_selectionTimeoutTimer.stop();
    m_pendingSyncCommandBroadcastId.clear();
    m_autoScanRequested = false;
    m_selectionSyncInFlight = false;
}

void SerialSession::syncAudioLoopState() {
    if (shouldKeepAudioLoopRunning()) {
        m_audioBackend.startLoopIfNeeded();
    } else {
        stopAudioLoop();
    }
}

void SerialSession::stopAudioLoop() {
    m_audioBackend.stopLoop();
}

bool SerialSession::shouldKeepAudioLoopRunning() const {
    return m_parser.receiverState() == ReceiverState::Streaming;
}

bool SerialSession::shouldAutoScan() const {
    return !m_connectedPort.isEmpty() &&
        !m_selectionSyncInFlight &&
        m_pendingSyncCommandBroadcastId.isEmpty() &&
        !m_scanRecoveryInFlight &&
        m_parser.receiverState() != ReceiverState::Streaming &&
        m_parser.receiverState() != ReceiverState::Syncing &&
        m_parser.receiverState() != ReceiverState::PinRequest;
}

bool SerialSession::hasAnotherActiveBroadcast(const QString &broadcastId) const {
    if (!m_hasLastBAStatus) {
        return false;
    }
    const bool active = m_lastBAStatus.paSync != 0 || m_lastBAStatus.bisSync != 0 ||
        m_parser.receiverState() == ReceiverState::Streaming ||
        m_parser.receiverState() == ReceiverState::Syncing;
    return active && m_lastBAStatus.broadcastId != broadcastId;
}

bool SerialSession::isActiveBroadcast(const QString &broadcastId) const {
    if (!m_hasLastBAStatus || m_lastBAStatus.broadcastId != broadcastId) {
        return false;
    }
    return m_lastBAStatus.paSync != 0 || m_lastBAStatus.bisSync != 0 ||
        m_parser.receiverState() == ReceiverState::Streaming ||
        m_parser.receiverState() == ReceiverState::Syncing;
}

void SerialSession::applySavedPins() {
    QList<Broadcast> &broadcasts = m_parser.mutableBroadcasts();
    if (broadcasts.isEmpty()) {
        return;
    }

    for (Broadcast &broadcast : broadcasts) {
        broadcast.pin = savedPin(broadcast.broadcastId);
    }
}

QString SerialSession::savedPin(const QString &broadcastId) const {
    return m_settings.value(QString("pins/%1").arg(broadcastId)).toString();
}

void SerialSession::savePin(const QString &broadcastId, const QString &pin) {
    m_settings.setValue(QString("pins/%1").arg(broadcastId), pin);
    m_settings.sync();
    if (m_settings.status() != QSettings::NoError) {
        appendLog(QString("Failed to persist PIN for broadcast %1").arg(broadcastId));
        return;
    }
    for (Broadcast &broadcast : m_parser.mutableBroadcasts()) {
        if (broadcast.broadcastId == broadcastId) {
            broadcast.pin = pin;
        }
    }
    appendLog(QString("Saved PIN for broadcast %1").arg(broadcastId));
}

QList<QString> SerialSession::discoverPorts() const {
    QList<QString> result;
    const auto ports = QSerialPortInfo::availablePorts();
    for (const QSerialPortInfo &info : ports) {
        const QString blob = (info.portName() + " " + info.description() + " " +
            info.manufacturer() + " " + info.serialNumber()).toLower();
        if (blob.contains("fma120") || blob.contains("floogoo") || blob.contains("flairmesh")) {
            result.append(info.systemLocation());
        }
    }
    result.removeDuplicates();
    return result;
}

QString SerialSession::preferredPort(const QList<QString> &ports) const {
    if (ports.isEmpty()) {
        return {};
    }
    for (const QString &port : ports) {
        if (port.contains("ttyACM")) {
            return port;
        }
    }
    return ports.first();
}

Broadcast *SerialSession::findBroadcast(const QString &broadcastId) {
    QList<Broadcast> &broadcasts = m_parser.mutableBroadcasts();
    for (Broadcast &broadcast : broadcasts) {
        if (broadcast.broadcastId == broadcastId) {
            return &broadcast;
        }
    }
    return nullptr;
}

const Broadcast *SerialSession::findBroadcast(const QString &broadcastId) const {
    const QList<Broadcast> &broadcasts = m_parser.broadcasts();
    for (const Broadcast &broadcast : broadcasts) {
        if (broadcast.broadcastId == broadcastId) {
            return &broadcast;
        }
    }
    return nullptr;
}
