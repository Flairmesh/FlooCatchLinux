#pragma once

#include "SerialSession.h"

#include <QMainWindow>
#include <QCloseEvent>

class QLabel;
class QListWidget;
class QListWidgetItem;
class QPushButton;
class QTextEdit;
class QToolButton;
class QWidget;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

protected:
    void closeEvent(QCloseEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private slots:
    void refreshPortsUi();
    void refreshBroadcastsUi();
    void refreshStateUi();
    void appendLogLine(const QString &line);
    void requestPin(const PinPromptContext &context);
    void toggleExpertPanel();

private:
    QString receiverStateLabel() const;
    QString badgeText(const Broadcast &broadcast) const;
    QWidget *buildBroadcastCard(const Broadcast &broadcast) const;

    SerialSession *m_session;
    QLabel *m_connectionLabel;
    QLabel *m_receiverStateLabel;
    QLabel *m_audioStatusLabel;
    QLabel *m_footerLabel;
    QLabel *m_expertConnectionLabel;
    QWidget *m_expertPanel;
    QListWidget *m_portList;
    QListWidget *m_broadcastList;
    QTextEdit *m_logView;
    QToolButton *m_expertButton;
    QPushButton *m_querySyncButton;
    QPushButton *m_scanButton;
    QPushButton *m_stopScanButton;
    QPushButton *m_syncSelectedButton;
    QPushButton *m_stopSyncButton;
    bool m_ignoreDoubleClickRelease = false;
};
