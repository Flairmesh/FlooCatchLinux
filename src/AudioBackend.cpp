#include "AudioBackend.h"

#include <QRegularExpression>

AudioBackend::AudioBackend(QObject *parent)
    : QObject(parent) {
}

AudioBackend::~AudioBackend() {
    stopLoop();
}

QString AudioBackend::statusText() const {
    return m_status;
}

bool AudioBackend::isAvailable() const {
    return m_available;
}

void AudioBackend::startLoopIfNeeded() {
    restartLoopIfNeeded();
}

void AudioBackend::stopLoop() {
    if (m_loopProcess) {
        m_loopProcess->terminate();
        if (!m_loopProcess->waitForFinished(1500)) {
            m_loopProcess->kill();
            m_loopProcess->waitForFinished(1000);
        }
        m_loopProcess->deleteLater();
        m_loopProcess = nullptr;
    }
    m_activeInputSerial.clear();
    m_activeOutputSerial.clear();
    m_activeOutputDescription.clear();
    setStatus("Idle");
}

void AudioBackend::refreshOutputRouteIfNeeded() {
    restartLoopIfNeeded();
}

AudioBackend::AudioNode AudioBackend::findPreferredInputNode() const {
    const QString output = runAndCapture("pw-cli", {"ls", "Node"});
    QList<QString> blocks;
    QString currentBlock;
    const QStringList lines = output.split('\n');
    for (const QString &line : lines) {
        if (line.startsWith("\tid ") || line.startsWith("id ")) {
            if (!currentBlock.trimmed().isEmpty()) {
                blocks.append(currentBlock);
            }
            currentBlock = line + '\n';
        } else if (!currentBlock.isEmpty()) {
            currentBlock += line + '\n';
        }
    }
    if (!currentBlock.trimmed().isEmpty()) {
        blocks.append(currentBlock);
    }
    const QStringList preferredTokens = {"fma120", "floogoo"};

    for (const QString &block : blocks) {
        if (!block.contains("media.class = \"Audio/Source\"")) {
            continue;
        }

        QRegularExpression serialRe("object\\.serial = \"([^\"]+)\"");
        QRegularExpression nameRe("node\\.name = \"([^\"]+)\"");
        QRegularExpression descRe("node\\.description = \"([^\"]+)\"");
        QRegularExpression nickRe("node\\.nick = \"([^\"]+)\"");

        const QString serial = serialRe.match(block).captured(1);
        const QString name = nameRe.match(block).captured(1);
        const QString description = descRe.match(block).captured(1);
        const QString nick = nickRe.match(block).captured(1);
        const QString blob = (name + " " + description + " " + nick).toLower();
        for (const QString &token : preferredTokens) {
            if (blob.contains(token) && !serial.isEmpty()) {
                return {serial, name, description.isEmpty() ? nick : description};
            }
        }
    }

    return {};
}

AudioBackend::AudioNode AudioBackend::currentDefaultOutputNode() const {
    const QString output = runAndCapture("wpctl", {"inspect", "@DEFAULT_AUDIO_SINK@"});
    QRegularExpression serialRe("\\* object\\.serial = \"([^\"]+)\"");
    QRegularExpression nameRe("\\* node\\.name = \"([^\"]+)\"");
    QRegularExpression descRe("\\* node\\.description = \"([^\"]+)\"");

    return {
        serialRe.match(output).captured(1),
        nameRe.match(output).captured(1),
        descRe.match(output).captured(1)
    };
}

QString AudioBackend::runAndCapture(const QString &program, const QStringList &arguments, int *exitCode) const {
    QProcess process;
    process.start(program, arguments);
    if (!process.waitForStarted(1500)) {
        if (exitCode) {
            *exitCode = -1;
        }
        return {};
    }
    process.closeWriteChannel();
    process.waitForFinished(3000);
    if (exitCode) {
        *exitCode = process.exitCode();
    }
    return QString::fromUtf8(process.readAllStandardOutput());
}

void AudioBackend::restartLoopIfNeeded() {
    const AudioNode input = findPreferredInputNode();
    if (input.serial.isEmpty()) {
        const bool alreadyReported = (m_status == "No FMA120 input");
        stopLoop();
        setStatus("No FMA120 input");
        if (!alreadyReported) {
            emit logLine("Audio loop idle: no matching PipeWire input source found for FMA120.");
        }
        return;
    }

    const AudioNode output = currentDefaultOutputNode();
    if (output.serial.isEmpty() || output.name.isEmpty()) {
        const bool alreadyReported = (m_status == "No output sink");
        stopLoop();
        setStatus("No output sink");
        if (!alreadyReported) {
            emit logLine("Audio loop idle: no default PipeWire output sink found.");
        }
        return;
    }

    const bool unchanged =
        m_loopProcess &&
        m_loopProcess->state() != QProcess::NotRunning &&
        m_activeInputSerial == input.serial &&
        m_activeOutputSerial == output.serial;
    if (unchanged) {
        setStatus(QString("On %1").arg(output.description));
        return;
    }

    stopLoop();

    m_loopProcess = new QProcess(this);
    connect(m_loopProcess, &QProcess::readyReadStandardError, this, [this]() {
        if (!m_loopProcess) {
            return;
        }
        const QString text = QString::fromUtf8(m_loopProcess->readAllStandardError()).trimmed();
        if (!text.isEmpty()) {
            emit logLine("pw-loopback: " + text);
        }
    });
    connect(m_loopProcess, &QProcess::errorOccurred, this, [this](QProcess::ProcessError) {
        const QString message = m_loopProcess ? m_loopProcess->errorString() : QString("unknown process error");
        setStatus("Audio failed");
        emit logLine("Audio loop failed: " + message);
    });
    connect(m_loopProcess,
            qOverload<int, QProcess::ExitStatus>(&QProcess::finished),
            this,
            [this](int exitCode, QProcess::ExitStatus exitStatus) {
                const bool expected = (m_status == "Idle");
                Q_UNUSED(exitStatus)
                if (!expected) {
                    setStatus("Audio stopped");
                    emit logLine(QString("pw-loopback exited with code %1").arg(exitCode));
                }
            });

    const QString loopName = "floocatchlinux-loopback";
    m_loopProcess->start("pw-loopback", {
        "--name", loopName,
        "--capture", input.serial,
        "--playback", output.name
    });

    if (!m_loopProcess->waitForStarted(2000)) {
        const QString message = m_loopProcess->errorString();
        m_loopProcess->deleteLater();
        m_loopProcess = nullptr;
        setStatus("Audio failed");
        emit logLine("Failed to start pw-loopback: " + message);
        return;
    }

    m_activeInputSerial = input.serial;
    m_activeOutputSerial = output.serial;
    m_activeOutputDescription = output.description;
    setStatus(QString("On %1").arg(output.description));
    emit logLine(QString("Audio loop started from %1 to %2")
                     .arg(input.description.isEmpty() ? input.name : input.description,
                          output.description));
}

void AudioBackend::setStatus(const QString &status) {
    if (m_status == status) {
        return;
    }
    m_status = status;
    emit statusChanged(m_status);
}
