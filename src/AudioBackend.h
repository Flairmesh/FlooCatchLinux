#pragma once

#include <QObject>
#include <QProcess>
#include <QString>

class AudioBackend : public QObject {
    Q_OBJECT

public:
    explicit AudioBackend(QObject *parent = nullptr);
    ~AudioBackend() override;

    QString statusText() const;
    bool isAvailable() const;

public slots:
    void startLoopIfNeeded();
    void stopLoop();
    void refreshOutputRouteIfNeeded();

signals:
    void logLine(const QString &line);
    void statusChanged(const QString &status);

private:
    struct AudioNode {
        QString serial;
        QString name;
        QString description;
    };

    AudioNode findPreferredInputNode() const;
    AudioNode currentDefaultOutputNode() const;
    QString runAndCapture(const QString &program, const QStringList &arguments, int *exitCode = nullptr) const;
    void restartLoopIfNeeded();
    void setStatus(const QString &status);

    QString m_status = "Idle";
    bool m_available = true;
    QString m_activeInputSerial;
    QString m_activeOutputSerial;
    QString m_activeOutputDescription;
    QProcess *m_loopProcess = nullptr;
};
