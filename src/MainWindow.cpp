#include "MainWindow.h"
#include "Localization.h"

#include <QAbstractButton>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QProgressBar>
#include <QPushButton>
#include <QStatusBar>
#include <QTextEdit>
#include <QDesktopServices>
#include <QEvent>
#include <QScrollBar>
#include <QShortcut>
#include <QToolButton>
#include <QUrl>
#include <QVBoxLayout>
#include <QWidget>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_session(new SerialSession(this)) {
    setWindowTitle("FlooCatch");
    resize(640, 620);

    QWidget *central = new QWidget(this);
    QVBoxLayout *root = new QVBoxLayout(central);
    root->setContentsMargins(18, 18, 18, 18);
    root->setSpacing(14);

    QHBoxLayout *header = new QHBoxLayout;
    header->setSpacing(16);

    QLabel *logoLabel = new QLabel;
    QPixmap logo(":/FlooCastHeader.png");
    logoLabel->setPixmap(logo.scaledToHeight(72, Qt::SmoothTransformation));
    logoLabel->setMinimumWidth(260);
    logoLabel->setStyleSheet("background: #17324d; border: 1px solid #254763; border-radius: 18px; padding: 10px;");

    QVBoxLayout *statusStack = new QVBoxLayout;
    QLabel *title = new QLabel("FlooCatch");
    title->setStyleSheet("font-size: 24px; font-weight: 700;");
    m_connectionLabel = new QLabel(L10n::t("no_device_connected"));
    m_receiverStateLabel = new QLabel(QString("%1: %2").arg(L10n::t("receiver"), L10n::receiverState(ReceiverState::Unknown)));
    m_audioStatusLabel = new QLabel(QString("%1: %2").arg(L10n::t("audio"), L10n::t("idle")));
    m_connectionLabel->setStyleSheet("font-size: 14px; font-weight: 600;");
    statusStack->addWidget(title);
    statusStack->addWidget(m_connectionLabel);
    statusStack->addWidget(m_receiverStateLabel);
    statusStack->addWidget(m_audioStatusLabel);

    header->addWidget(logoLabel, 0, Qt::AlignTop);
    header->addLayout(statusStack, 1);
    header->addStretch();

    QIcon expertIcon = QIcon::fromTheme("settings-symbolic");
    if (expertIcon.isNull()) {
        expertIcon = QIcon::fromTheme("preferences-system-symbolic");
    }
    if (expertIcon.isNull()) {
        expertIcon = QIcon::fromTheme("emblem-system-symbolic");
    }
    if (expertIcon.isNull()) {
        expertIcon = QIcon::fromTheme("configure");
    }

    m_expertButton = new QToolButton;
    m_expertButton->setCheckable(true);
    m_expertButton->setIcon(expertIcon);
    m_expertButton->setToolTip(L10n::t("expert_panel"));
    m_expertButton->setToolButtonStyle(Qt::ToolButtonIconOnly);
    m_expertButton->setIconSize(QSize(18, 18));
    m_expertButton->setFixedSize(34, 34);
    m_expertButton->setAutoRaise(false);
    m_scanButton = new QPushButton(L10n::t("start_scan"));
    m_stopScanButton = new QPushButton(L10n::t("stop_scan"));
    m_stopSyncButton = new QPushButton(L10n::t("stop_sync"));
    header->addWidget(m_expertButton);

    root->addLayout(header);

    QWidget *broadcastsBox = new QWidget;
    QVBoxLayout *broadcastsLayout = new QVBoxLayout(broadcastsBox);
    broadcastsLayout->setContentsMargins(0, 0, 0, 0);
    QLabel *broadcastsTitle = new QLabel(L10n::t("broadcasts"));
    broadcastsTitle->setStyleSheet("font-size: 16px; font-weight: 700;");
    m_broadcastList = new QListWidget(broadcastsBox);
    m_broadcastList->setMinimumHeight(240);
    m_broadcastList->setFrameShape(QFrame::NoFrame);
    m_broadcastList->setSpacing(6);
    m_broadcastList->setStyleSheet("QListWidget { background: transparent; }");
    m_broadcastList->viewport()->installEventFilter(this);
    broadcastsLayout->addWidget(broadcastsTitle);
    broadcastsLayout->addWidget(m_broadcastList);
    root->addWidget(broadcastsBox, 1);

    m_expertPanel = new QGroupBox(L10n::t("expert_panel"));
    QVBoxLayout *expertLayout = new QVBoxLayout(m_expertPanel);

    QHBoxLayout *controlsLayout = new QHBoxLayout;
    m_querySyncButton = new QPushButton(L10n::t("query_sync"));
    controlsLayout->addWidget(m_scanButton);
    controlsLayout->addWidget(m_stopScanButton);
    m_syncSelectedButton = new QPushButton(L10n::t("sync_selected"));
    controlsLayout->addWidget(m_querySyncButton);
    controlsLayout->addWidget(m_syncSelectedButton);
    controlsLayout->addWidget(m_stopSyncButton);
    controlsLayout->addStretch();
    m_expertConnectionLabel = new QLabel(L10n::t("disconnected"));
    m_expertConnectionLabel->setStyleSheet("font-weight: 600; color: palette(mid);");
    controlsLayout->addWidget(m_expertConnectionLabel);
    expertLayout->addLayout(controlsLayout);

    QGroupBox *logBox = new QGroupBox(L10n::t("session_log"));
    QVBoxLayout *logLayout = new QVBoxLayout(logBox);
    m_logView = new QTextEdit(logBox);
    m_logView->setReadOnly(true);
    m_logView->setMinimumHeight(220);
    logLayout->addWidget(m_logView);
    expertLayout->addWidget(logBox);

    m_expertPanel->setVisible(false);
    root->addWidget(m_expertPanel);

    QHBoxLayout *footerLayout = new QHBoxLayout;
    footerLayout->setSpacing(12);
    QLabel *copyrightLabel = new QLabel(L10n::t("copyright"));
    QLabel *versionLabel = new QLabel(QStringLiteral(FLOOCATCH_VERSION));
    QLabel *supportLink = new QLabel(QString("<a href=\"https://www.flairmesh.com/Dongle/FMA120.html#receiver\">%1</a>").arg(L10n::t("support")));
    supportLink->setTextFormat(Qt::RichText);
    supportLink->setTextInteractionFlags(Qt::TextBrowserInteraction);
    supportLink->setOpenExternalLinks(true);
    footerLayout->addWidget(copyrightLabel);
    footerLayout->addStretch();
    footerLayout->addWidget(versionLabel);
    footerLayout->addWidget(supportLink);
    root->addLayout(footerLayout);

    setCentralWidget(central);

    connect(m_expertButton, &QPushButton::clicked, this, &MainWindow::toggleExpertPanel);
    connect(m_querySyncButton, &QPushButton::clicked, m_session, &SerialSession::sendPresetQuerySync);
    connect(m_scanButton, &QPushButton::clicked, m_session, &SerialSession::sendPresetScanStart);
    connect(m_stopScanButton, &QPushButton::clicked, m_session, &SerialSession::sendPresetScanStop);
    connect(m_syncSelectedButton, &QPushButton::clicked, m_session, &SerialSession::sendPresetSyncSelected);
    connect(m_stopSyncButton, &QPushButton::clicked, m_session, &SerialSession::sendPresetStopSync);

    auto activateBroadcast = [this](QListWidgetItem *item) {
        if (!item) {
            return;
        }
        const QString broadcastId = item->data(Qt::UserRole).toString();
        if (broadcastId.isEmpty()) {
            return;
        }
        // Sync can rebuild the list. Let the view finish dispatching the click first.
        QMetaObject::invokeMethod(this, [this, broadcastId] {
            m_session->selectBroadcast(broadcastId);
            refreshStateUi();
        }, Qt::QueuedConnection);
    };
    connect(m_broadcastList, &QListWidget::itemClicked, this, activateBroadcast);
    for (const auto key : {Qt::Key_Return, Qt::Key_Enter}) {
        auto *shortcut = new QShortcut(QKeySequence(key), m_broadcastList);
        shortcut->setContext(Qt::WidgetShortcut);
        connect(shortcut, &QShortcut::activated, this, [this, activateBroadcast] {
            activateBroadcast(m_broadcastList->currentItem());
        });
    }

    connect(m_session, &SerialSession::broadcastsChanged, this, &MainWindow::refreshBroadcastsUi);
    connect(m_session, &SerialSession::stateChanged, this, &MainWindow::refreshStateUi);
    connect(m_session, &SerialSession::connectionChanged, this, &MainWindow::refreshStateUi);
    connect(m_session, &SerialSession::audioStatusChanged, this, &MainWindow::refreshStateUi);
    connect(m_session, &SerialSession::logLineAdded, this, &MainWindow::appendLogLine);
    connect(m_session, &SerialSession::pinRequested, this, &MainWindow::requestPin);

    m_session->startMonitoring();
    refreshBroadcastsUi();
    refreshStateUi();
    if (statusBar()) {
        statusBar()->hide();
    }
}

void MainWindow::refreshPortsUi() {
    if (!m_portList) {
        return;
    }
    m_portList->clear();
    const QList<QString> ports = m_session->availablePorts();
    for (const QString &port : ports) {
        QListWidgetItem *item = new QListWidgetItem(port, m_portList);
        item->setData(Qt::UserRole, port);
        if (port == m_session->connectedPort()) {
            item->setText(port + "  [connected]");
        }
    }
}

void MainWindow::refreshBroadcastsUi() {
    m_broadcastList->clear();
    const QList<Broadcast> broadcasts = m_session->broadcasts();
    for (const Broadcast &broadcast : broadcasts) {
        QListWidgetItem *item = new QListWidgetItem(m_broadcastList);
        item->setData(Qt::UserRole, broadcast.broadcastId);
        QWidget *card = buildBroadcastCard(broadcast);
        card->setAttribute(Qt::WA_TransparentForMouseEvents);
        item->setSizeHint(card->sizeHint());
        m_broadcastList->addItem(item);
        m_broadcastList->setItemWidget(item, card);
        if (broadcast.broadcastId == m_session->selectedBroadcastId()) {
            m_broadcastList->setCurrentItem(item);
        }
    }
}

void MainWindow::refreshStateUi() {
    const bool connected = m_session->isConnected();
    m_connectionLabel->setText(connected
        ? L10n::t("device_connected")
        : L10n::t("no_device_connected"));
    m_connectionLabel->setStyleSheet(QString("font-size: 14px; font-weight: 600; color: %1;")
        .arg(connected ? "#0b6b3a" : "#d97706"));
    m_receiverStateLabel->setText(QString("%1: %2").arg(L10n::t("receiver"), receiverStateLabel()));
    m_audioStatusLabel->setText(QString("%1: %2").arg(L10n::t("audio"), L10n::audioStatus(m_session->audioStatus())));
    m_syncSelectedButton->setEnabled(m_session->hasSelectedBroadcast());
    m_expertConnectionLabel->setText(connected ? L10n::t("connected") : L10n::t("disconnected"));
    m_expertConnectionLabel->setStyleSheet(QString("font-weight: 600; color: %1;")
        .arg(connected ? "#0b6b3a" : "#d97706"));
}

void MainWindow::appendLogLine(const QString &line) {
    m_logView->append(line);
    if (QScrollBar *scrollBar = m_logView->verticalScrollBar()) {
        scrollBar->setValue(scrollBar->maximum());
    }
}

void MainWindow::requestPin(const PinPromptContext &context) {
    auto *dialog = new QDialog(this);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setWindowTitle(L10n::t("pin_required"));

    QVBoxLayout *layout = new QVBoxLayout(dialog);
    const QString broadcastName = context.broadcastName.isEmpty() ? L10n::t("this_broadcast") : context.broadcastName;
    QLabel *label = new QLabel(L10n::f("enter_pin_for_broadcast_format", broadcastName), dialog);
    QLineEdit *pinEdit = new QLineEdit(dialog);
    pinEdit->setEchoMode(QLineEdit::Password);

    layout->addWidget(label);
    layout->addWidget(pinEdit);

    QDialogButtonBox *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, dialog);
    if (QAbstractButton *okButton = buttons->button(QDialogButtonBox::Ok)) {
        okButton->setText(L10n::t("submit"));
        okButton->setEnabled(false);
        connect(pinEdit, &QLineEdit::textChanged, okButton, [okButton](const QString &text) {
            okButton->setEnabled(!text.trimmed().isEmpty());
        });
    }
    if (QAbstractButton *cancelButton = buttons->button(QDialogButtonBox::Cancel)) {
        cancelButton->setText(L10n::t("cancel"));
    }
    layout->addWidget(buttons);

    connect(buttons, &QDialogButtonBox::accepted, dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, dialog, &QDialog::reject);
    connect(dialog, &QDialog::accepted, this, [this, pinEdit] {
        const QString pin = pinEdit->text();
        m_session->submitPinCode(pin);
    });
    const auto cancelConnection = connect(dialog, &QDialog::rejected, this, [this] {
        m_session->cancelPinEntry();
    });
    connect(m_session, &SerialSession::pinRequestCleared, dialog, [dialog, cancelConnection] {
        disconnect(cancelConnection);
        dialog->reject();
    });
    dialog->open();
}

void MainWindow::toggleExpertPanel() {
    const bool visible = m_expertButton->isChecked();
    m_expertPanel->setVisible(visible);
    const int targetHeight = visible ? 760 : 620;
    const int targetWidth = visible ? 940 : 900;
    resize(targetWidth, targetHeight);
    adjustSize();
}

void MainWindow::closeEvent(QCloseEvent *event) {
    m_session->stopMonitoring();
    m_session->prepareForTermination();
    QMainWindow::closeEvent(event);
}

bool MainWindow::eventFilter(QObject *watched, QEvent *event) {
    if (watched == m_broadcastList->viewport()) {
        if (event->type() == QEvent::MouseButtonDblClick) {
            m_ignoreDoubleClickRelease = true;
            return true;
        }
        if (event->type() == QEvent::MouseButtonPress) {
            m_ignoreDoubleClickRelease = false;
        }
        if (event->type() == QEvent::MouseButtonRelease && m_ignoreDoubleClickRelease) {
            m_ignoreDoubleClickRelease = false;
            return true;
        }
    }
    return QMainWindow::eventFilter(watched, event);
}

QString MainWindow::receiverStateLabel() const {
    return L10n::receiverState(m_session->receiverState());
}

QString MainWindow::badgeText(const Broadcast &broadcast) const {
    QStringList badges;
    if (broadcast.encrypted) {
        badges << L10n::t("enc");
    }
    if (!broadcast.pin.isEmpty()) {
        badges << "PIN";
    }
    if (broadcast.isSyncing) {
        badges << L10n::t("sync");
    }
    if (broadcast.streaming) {
        badges << L10n::t("live");
    }
    return badges.isEmpty() ? QString() : QString("  [%1]").arg(badges.join(" "));
}

QWidget *MainWindow::buildBroadcastCard(const Broadcast &broadcast) const {
    QWidget *card = new QWidget;
    const bool selected = (broadcast.broadcastId == m_session->selectedBroadcastId());
    card->setStyleSheet(QString(
        "QWidget { background: palette(base); border: %1px solid %2; border-radius: 14px; }"
        "QLabel { border: none; background: transparent; }"
        "QProgressBar { border: 1px solid palette(mid); border-radius: 5px; background: palette(alternate-base); }"
        "QProgressBar::chunk { background: #2b6cb0; border-radius: 4px; }")
        .arg(selected ? 2 : 1)
        .arg(selected ? "#2b6cb0" : "#c9d3dd"));

    QVBoxLayout *layout = new QVBoxLayout(card);
    layout->setContentsMargins(14, 12, 14, 12);
    layout->setSpacing(8);

    QHBoxLayout *top = new QHBoxLayout;
    auto loadThemeIcon = [](const QStringList &names, const QSize &size) {
        for (const QString &name : names) {
            const QIcon icon = QIcon::fromTheme(name);
            if (!icon.isNull()) {
                return icon.pixmap(size);
            }
        }
        return QPixmap();
    };

    auto makeSpeakerBase = [](const QColor &color) {
        QPixmap pixmap(18, 18);
        pixmap.fill(Qt::transparent);
        QPainter painter(&pixmap);
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.setPen(Qt::NoPen);
        painter.setBrush(color);
        QPainterPath speaker;
        speaker.moveTo(3, 7);
        speaker.lineTo(7, 7);
        speaker.lineTo(11, 4);
        speaker.lineTo(11, 14);
        speaker.lineTo(7, 11);
        speaker.lineTo(3, 11);
        speaker.closeSubpath();
        painter.drawPath(speaker);
        return pixmap;
    };

    auto addCheckOverlay = [](QPixmap &pixmap, const QColor &color) {
        QPainter painter(&pixmap);
        painter.setRenderHint(QPainter::Antialiasing, true);
        QPen pen(color, 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
        painter.setPen(pen);
        painter.drawLine(QPointF(12.8, 9.6), QPointF(14.4, 11.2));
        painter.drawLine(QPointF(14.4, 11.2), QPointF(17.2, 7.1));
    };

    auto addWaveOverlay = [](QPixmap &pixmap, const QColor &color) {
        QPainter painter(&pixmap);
        painter.setRenderHint(QPainter::Antialiasing, true);
        QPen wavePen(color);
        wavePen.setWidthF(1.6);
        wavePen.setCapStyle(Qt::RoundCap);
        painter.setPen(wavePen);
        painter.setBrush(Qt::NoBrush);
        painter.drawArc(QRectF(9.5, 4.5, 5.0, 9.0), -45 * 16, 90 * 16);
        painter.drawArc(QRectF(11.5, 2.5, 5.0, 13.0), -45 * 16, 90 * 16);
    };

    auto makeLeadingIcon = [&]() -> QPixmap {
        if (broadcast.isAnnouncement) {
            QPixmap pixmap = makeSpeakerBase(QColor("#2563eb"));
            if (broadcast.streaming) {
                addWaveOverlay(pixmap, QColor("#2563eb"));
            } else if (broadcast.isSyncing) {
                addCheckOverlay(pixmap, QColor("#2563eb"));
            }
            return pixmap;
        }

        if (broadcast.streaming) {
            QPixmap pixmap = loadThemeIcon(
                {"audio-x-generic-symbolic", "media-playback-start-symbolic", "audio-x-generic"},
                QSize(18, 18));
            if (!pixmap.isNull()) {
                return pixmap;
            }
        }

        return QPixmap();
    };

    const QPixmap leadingIcon = makeLeadingIcon();
    QLabel *iconLabel = new QLabel;
    iconLabel->setFixedSize(20, 20);
    iconLabel->setAlignment(Qt::AlignCenter);
    if (!leadingIcon.isNull()) {
        iconLabel->setPixmap(leadingIcon);
    }
    top->addWidget(iconLabel);

    QLabel *nameLabel = new QLabel(broadcast.name.isEmpty() ? broadcast.broadcastId : broadcast.name);
    nameLabel->setStyleSheet("font-size: 16px; font-weight: 700;");
    top->addWidget(nameLabel);
    top->addStretch();

    auto addTextChip = [&top](const QString &text, const QString &bg, const QString &fg) {
        QLabel *chip = new QLabel(text);
        chip->setStyleSheet(QString("padding: 3px 8px; border-radius: 9px; background: %1; color: %2; font-weight: 700;")
            .arg(bg, fg));
        top->addWidget(chip);
    };

    auto addIconChip = [&top](const QIcon &icon, const QString &fallback, const QString &bg, const QString &fg) {
        QLabel *chip = new QLabel;
        if (!icon.isNull()) {
            chip->setPixmap(icon.pixmap(16, 16));
        } else {
            chip->setText(fallback);
            chip->setStyleSheet(QString("font-size: 11px; font-weight: 700; color: %1;").arg(fg));
        }
        chip->setAlignment(Qt::AlignCenter);
        chip->setFixedSize(28, 24);
        chip->setStyleSheet(QString("border-radius: 9px; background: %1; color: %2;").arg(bg, fg));
        top->addWidget(chip);
    };

    auto makeLockFallbackIcon = [](const QColor &color) {
        QPixmap pixmap(16, 16);
        pixmap.fill(Qt::transparent);
        QPainter painter(&pixmap);
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.setPen(Qt::NoPen);
        painter.setBrush(color);
        painter.drawRoundedRect(QRectF(3.0, 7.0, 10.0, 7.0), 2.0, 2.0);
        QPen pen(color, 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
        painter.setPen(pen);
        painter.setBrush(Qt::NoBrush);
        painter.drawArc(QRectF(4.5, 1.8, 7.0, 8.0), 30 * 16, 120 * 16);
        return QIcon(pixmap);
    };

    if (broadcast.encrypted) {
        QIcon lockIcon = QIcon::fromTheme("system-lock-screen-symbolic");
        if (lockIcon.isNull()) {
            lockIcon = QIcon::fromTheme("object-locked-symbolic");
        }
        if (lockIcon.isNull()) {
            lockIcon = QIcon::fromTheme("changes-prevent-symbolic");
        }
        if (lockIcon.isNull()) {
            lockIcon = QIcon::fromTheme("emblem-readonly-symbolic");
        }
        if (lockIcon.isNull()) {
            lockIcon = makeLockFallbackIcon(QColor("#915f00"));
        }
        addIconChip(lockIcon, "", "#fff3cd", "#915f00");
    }
    if (!broadcast.pin.isEmpty()) {
        addIconChip(QIcon::fromTheme("dialog-password-symbolic"), "PIN", "#d7f4ea", "#116149");
    }
    if (broadcast.isSyncing) {
        addTextChip(L10n::t("sync"), "#dbeafe", "#1d4ed8");
    }
    if (broadcast.streaming) {
        addTextChip(L10n::t("live"), "#dcfce7", "#166534");
    }
    layout->addLayout(top);

    if (broadcast.isSyncing && !broadcast.streaming) {
        QProgressBar *progress = new QProgressBar;
        progress->setRange(0, 0);
        progress->setTextVisible(false);
        progress->setFixedHeight(10);
        layout->addWidget(progress);
    }

    return card;
}
