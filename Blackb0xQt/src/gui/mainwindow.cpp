#include "mainwindow.h"
#include "dfuhelper.h"
#include <QtWidgets/QApplication>
#include <QtWidgets/QMessageBox>
#include <QtWidgets/QStyle>
#include <QtGui/QScreen>
#include <QtCore/QDebug>

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setupUI();
    
    m_blackb0x = Blackb0x::instance();
    m_blackb0x->setMainWindow(this);
    m_blackb0x->setup();
    
    // Connect signals
    connect(m_blackb0x, &Blackb0x::deviceConnected, this, &MainWindow::onDeviceConnected);
    connect(m_blackb0x, &Blackb0x::deviceDisconnected, this, &MainWindow::onDeviceDisconnected);
    connect(m_blackb0x, &Blackb0x::progressUpdated, this, &MainWindow::onProgressUpdated);
    connect(m_blackb0x, &Blackb0x::statusUpdated, this, &MainWindow::onStatusUpdated);
    connect(m_blackb0x, &Blackb0x::jailbreakFinished, this, &MainWindow::onJailbreakFinished);
    
    // Initial state
    m_jailbreakButton->setEnabled(false);
    m_tetheredBootButton->setEnabled(false);
    m_statusLabel->setText("Please connect an Apple TV");
    m_instructionLabel->setText("Connect your Apple TV via USB");
    
    // Hide progress bars initially
    for (auto bar : m_progressBars) {
        bar->hide();
    }
    for (auto label : m_progressLabels) {
        label->hide();
    }
}

MainWindow::~MainWindow() {
    if (m_dfuHelper) {
        m_dfuHelper->close();
        m_dfuHelper->deleteLater();
    }
}

void MainWindow::setupUI() {
    setWindowTitle("Blackb0x - Apple TV 2/3 Jailbreak");
    setMinimumSize(800, 600);
    resize(900, 650);
    
    // Central widget
    m_centralWidget = new QWidget(this);
    setCentralWidget(m_centralWidget);
    
    m_mainLayout = new QVBoxLayout(m_centralWidget);
    m_mainLayout->setSpacing(15);
    m_mainLayout->setContentsMargins(20, 20, 20, 20);
    
    // Title
    QLabel* titleLabel = new QLabel("Blackb0x", this);
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setStyleSheet("font-size: 28px; font-weight: bold; color: #2196F3; margin-bottom: 10px;");
    m_mainLayout->addWidget(titleLabel);
    
    QLabel* subtitleLabel = new QLabel("Apple TV 2/3 Jailbreak Tool", this);
    subtitleLabel->setAlignment(Qt::AlignCenter);
    subtitleLabel->setStyleSheet("font-size: 14px; color: #666; margin-bottom: 20px;");
    m_mainLayout->addWidget(subtitleLabel);
    
    // Device selection area
    QLabel* deviceLabel = new QLabel("Select your Apple TV:", this);
    deviceLabel->setStyleSheet("font-size: 16px; font-weight: bold;");
    m_mainLayout->addWidget(deviceLabel);
    
    m_deviceScrollArea = new QScrollArea(this);
    m_deviceScrollArea->setWidgetResizable(true);
    m_deviceScrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_deviceScrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_deviceScrollArea->setFixedHeight(200);
    m_deviceScrollArea->setStyleSheet("QScrollArea { border: 1px solid #ddd; border-radius: 8px; background: #fafafa; }");
    
    m_deviceContainer = new QWidget(this);
    m_deviceLayout = new QHBoxLayout(m_deviceContainer);
    m_deviceLayout->setAlignment(Qt::AlignCenter);
    m_deviceLayout->setSpacing(20);
    m_deviceLayout->setContentsMargins(20, 20, 20, 20);
    
    m_deviceScrollArea->setWidget(m_deviceContainer);
    m_mainLayout->addWidget(m_deviceScrollArea);
    
    // Status and instruction
    m_statusLabel = new QLabel("Please connect an Apple TV", this);
    m_statusLabel->setAlignment(Qt::AlignCenter);
    m_statusLabel->setStyleSheet("font-size: 14px; color: #333; padding: 10px;");
    m_statusLabel->setWordWrap(true);
    m_mainLayout->addWidget(m_statusLabel);
    
    m_instructionLabel = new QLabel("Connect your Apple TV via USB", this);
    m_instructionLabel->setAlignment(Qt::AlignCenter);
    m_instructionLabel->setStyleSheet("font-size: 12px; color: #888; padding: 5px;");
    m_instructionLabel->setWordWrap(true);
    m_mainLayout->addWidget(m_instructionLabel);
    
    // Progress bars
    QWidget* progressContainer = new QWidget(this);
    QVBoxLayout* progressLayout = new QVBoxLayout(progressContainer);
    progressLayout->setSpacing(8);
    progressLayout->setContentsMargins(0, 10, 0, 0);
    
    for (int i = 1; i <= 5; ++i) {
        QWidget* progressRow = new QWidget(this);
        QHBoxLayout* rowLayout = new QHBoxLayout(progressRow);
        rowLayout->setContentsMargins(0, 0, 0, 0);
        rowLayout->setSpacing(10);
        
        QLabel* label = new QLabel(QString("Component %1:").arg(i), this);
        label->setFixedWidth(120);
        label->setStyleSheet("font-size: 12px; color: #555;");
        m_progressLabels[i] = label;
        
        QProgressBar* bar = new QProgressBar(this);
        bar->setRange(0, 100);
        bar->setValue(0);
        bar->setTextVisible(true);
        bar->setFormat("%p%");
        bar->setStyleSheet(
            "QProgressBar { border: 1px solid #ddd; border-radius: 4px; text-align: center; background: #f0f0f0; }"
            "QProgressBar::chunk { background: #2196F3; border-radius: 3px; }"
        );
        m_progressBars[i] = bar;
        
        rowLayout->addWidget(label);
        rowLayout->addWidget(bar);
        progressLayout->addWidget(progressRow);
    }
    
    m_mainLayout->addWidget(progressContainer);
    
    // Buttons
    QWidget* buttonContainer = new QWidget(this);
    QHBoxLayout* buttonLayout = new QHBoxLayout(buttonContainer);
    buttonLayout->setSpacing(15);
    buttonLayout->setContentsMargins(0, 20, 0, 0);
    
    m_jailbreakButton = new QPushButton("Install Jailbreak", this);
    m_jailbreakButton->setMinimumHeight(45);
    m_jailbreakButton->setStyleSheet(
        "QPushButton { background: #2196F3; color: white; border: none; border-radius: 6px; "
        "font-size: 16px; font-weight: bold; padding: 10px 30px; }"
        "QPushButton:hover { background: #1976D2; }"
        "QPushButton:pressed { background: #0D47A1; }"
        "QPushButton:disabled { background: #BDBDBD; }"
    );
    connect(m_jailbreakButton, &QPushButton::clicked, this, &MainWindow::onJailbreakClicked);
    
    m_tetheredBootButton = new QPushButton("Tethered Boot", this);
    m_tetheredBootButton->setMinimumHeight(45);
    m_tetheredBootButton->setStyleSheet(
        "QPushButton { background: #FF9800; color: white; border: none; border-radius: 6px; "
        "font-size: 16px; font-weight: bold; padding: 10px 30px; }"
        "QPushButton:hover { background: #F57C00; }"
        "QPushButton:pressed { background: #E65100; }"
        "QPushButton:disabled { background: #BDBDBD; }"
    );
    connect(m_tetheredBootButton, &QPushButton::clicked, this, &MainWindow::onTetheredBootClicked);
    
    buttonLayout->addStretch();
    buttonLayout->addWidget(m_jailbreakButton);
    buttonLayout->addWidget(m_tetheredBootButton);
    buttonLayout->addStretch();
    
    m_mainLayout->addWidget(buttonContainer);
    m_mainLayout->addStretch();
    
    // Footer
    QLabel* footerLabel = new QLabel(
        "Based on Blackb0x by NSSpiral | "
        "Exploits: SHAtter (A4), checkm8 (A5) | "
        "Untether: etasonATV, p0sixspwn",
        this
    );
    footerLabel->setAlignment(Qt::AlignCenter);
    footerLabel->setStyleSheet("font-size: 10px; color: #999; margin-top: 10px;");
    footerLabel->setWordWrap(true);
    m_mainLayout->addWidget(footerLabel);
}

void MainWindow::onDeviceConnected(const DeviceInfo& info) {
    if (m_ignoreDisconnect) return;
    
    qDebug() << "Device connected:" << info.modelString() << info.modeString() << "ECID:" << info.ecid;
    
    // Check if device already exists
    DeviceIcon* icon = nullptr;
    if (m_deviceIcons.contains(info.ecid)) {
        icon = m_deviceIcons[info.ecid];
        icon->updateInfo(info);
    } else {
        icon = new DeviceIcon(info, this);
        connect(icon, &DeviceIcon::clicked, this, &MainWindow::setSelectedDevice);
        m_deviceIcons[info.ecid] = icon;
        m_deviceLayout->addWidget(icon);
    }
    
    icon->show();
    arrangeIcons();
    
    // Update UI
    m_jailbreakButton->setEnabled(true);
    m_statusLabel->setText(QString("Found %1 device(s)").arg(m_deviceIcons.size()));
    
    // If device is in normal mode, check jailbreak status
    if (info.mode == DeviceMode::Normal) {
        m_instructionLabel->setText("Device connected in normal mode. Put it in DFU mode to jailbreak.");
    } else if (info.mode == DeviceMode::DFU) {
        m_instructionLabel->setText("Device in DFU mode. Click \"Install Jailbreak\" or \"Tethered Boot\".");
        if (m_selectedDevice && m_selectedDevice->ecid() == info.ecid) {
            // Auto-start if this was the selected device
            // (handled by Blackb0x core)
        }
    }
}

void MainWindow::onDeviceDisconnected(uint64_t ecid) {
    if (m_ignoreDisconnect) return;
    
    qDebug() << "Device disconnected ECID:" << ecid;
    
    if (m_deviceIcons.contains(ecid)) {
        DeviceIcon* icon = m_deviceIcons[ecid];
        
        if (m_selectedDevice == icon) {
            m_selectedDevice = nullptr;
            refreshInterface();
        }
        
        m_deviceLayout->removeWidget(icon);
        icon->deleteLater();
        m_deviceIcons.remove(ecid);
    }
    
    arrangeIcons();
    
    if (m_deviceIcons.isEmpty()) {
        m_jailbreakButton->setEnabled(false);
        m_tetheredBootButton->setEnabled(false);
        m_statusLabel->setText("Please connect an Apple TV");
        m_instructionLabel->setText("Connect your Apple TV via USB");
    }
}

void MainWindow::setSelectedDevice(DeviceIcon* icon) {
    if (m_ignoreDisconnect) return;
    
    m_selectedDevice = icon;
    m_blackb0x->setSelectedECID(icon->ecid());
    m_blackb0x->setSelectedUDID(icon->udid());
    m_blackb0x->setPwnedDFU(icon->pwnedDFU() != 0);
    
    // Update selection visuals
    for (auto deviceIcon : m_deviceIcons) {
        deviceIcon->setSelected(deviceIcon == icon);
    }
    
    refreshInterface();
}

void MainWindow::refreshInterface() {
    if (m_ignoreDisconnect) {
        m_jailbreakButton->hide();
        m_tetheredBootButton->hide();
        return;
    }
    
    m_jailbreakButton->show();
    m_tetheredBootButton->show();
    
    if (!m_selectedDevice) {
        m_jailbreakButton->setEnabled(false);
        m_tetheredBootButton->setEnabled(false);
        m_statusLabel->setText("Select an Apple TV");
        m_instructionLabel->setText("Click on a device to select it");
        return;
    }
    
    const DeviceInfo& info = m_selectedDevice->deviceInfo();
    
    if (info.jailbroken) {
        m_statusLabel->setText("Jailbreak Installed");
        
        if (info.jailbreakRunning) {
            m_statusLabel->setText("Jailbreak is active on device");
        }
        
        m_jailbreakButton->hide();
        m_tetheredBootButton->hide();
        
        if (info.model == DeviceModel::AppleTV2_1) {
            if (info.version != "6.1.4") {
                m_tetheredBootButton->show();
                m_tetheredBootButton->setEnabled(true);
            }
        }
    } else {
        if (info.mode == DeviceMode::Normal) {
            m_tetheredBootButton->hide();
            m_statusLabel->setText("Put device in DFU mode to continue");
            m_instructionLabel->setText("Hold MENU + DOWN until LED flashes rapidly");
        } else {
            m_statusLabel->setText("Click Jailbreak or Tethered Boot");
            m_instructionLabel->setText("Device in DFU mode - ready to proceed");
        }
        
        m_jailbreakButton->setEnabled(true);
        m_tetheredBootButton->setEnabled(info.mode == DeviceMode::DFU);
    }
}

void MainWindow::updateStatus(const QString& message) {
    m_statusLabel->setText(message);
}

void MainWindow::updateProgress(int slot, int progress) {
    if (m_progressBars.contains(slot)) {
        m_progressBars[slot]->setValue(progress);
        m_progressBars[slot]->show();
        m_progressLabels[slot]->show();
    }
}

void MainWindow::onJailbreakClicked() {
    if (!m_selectedDevice || m_selectedDevice->deviceInfo().mode != DeviceMode::DFU) {
        showDFUHelper();
        return;
    }
    
    m_jailbreakButton->setEnabled(false);
    m_tetheredBootButton->setEnabled(false);
    
    // Hide progress bars
    for (auto bar : m_progressBars) bar->setValue(0);
    
    m_blackb0x->startJailbreak();
}

void MainWindow::onTetheredBootClicked() {
    if (!m_selectedDevice || m_selectedDevice->deviceInfo().mode != DeviceMode::DFU) {
        showDFUHelper();
        return;
    }
    
    m_jailbreakButton->setEnabled(false);
    m_tetheredBootButton->setEnabled(false);
    
    for (auto bar : m_progressBars) bar->setValue(0);
    
    m_blackb0x->startTetheredBoot();
}

void MainWindow::onProgressUpdated(int slot, int progress) {
    updateProgress(slot, progress);
}

void MainWindow::onStatusUpdated(const QString& message) {
    m_statusLabel->setText(message);
}

void MainWindow::onJailbreakFinished(bool success, const QString& message) {
    m_jailbreakButton->setEnabled(true);
    m_tetheredBootButton->setEnabled(true);
    
    if (success) {
        QMessageBox::information(this, "Success", message);
        
        if (m_selectedDevice) {
            m_selectedDevice->setJailbroken(true);
            refreshInterface();
        }
    } else {
        QMessageBox::warning(this, "Failed", message);
        refreshInterface();
    }
    
    // Hide progress bars after a delay
    QTimer::singleShot(3000, this, [this]() {
        for (auto bar : m_progressBars) {
            bar->hide();
        }
        for (auto label : m_progressLabels) {
            label->hide();
        }
    });
}

void MainWindow::showDFUHelper() {
    if (!m_dfuHelper) {
        createDFUHelper();
    }
    
    // Position in center of main window
    QRect mainRect = frameGeometry();
    QPoint center = mainRect.center();
    m_dfuHelper->move(center.x() - m_dfuHelper->width() / 2,
                      center.y() - m_dfuHelper->height() / 2);
    
    // Disable main window
    setEnabled(false);
    m_dfuHelper->show();
    m_dfuHelper->raise();
    m_dfuHelper->activateWindow();
}

void MainWindow::hideDFUHelper() {
    if (m_dfuHelper) {
        m_dfuHelper->hide();
    }
    setEnabled(true);
    
    // If device is now in DFU, start the operation
    if (m_selectedDevice && m_selectedDevice->deviceInfo().mode == DeviceMode::DFU) {
        // The Blackb0x core will handle auto-start
    }
}

void MainWindow::createDFUHelper() {
    m_dfuHelper = new DFUHelper(this);
    connect(m_dfuHelper, &DFUHelper::closed, this, &MainWindow::hideDFUHelper);
}

void MainWindow::arrangeIcons() {
    int count = m_deviceIcons.size();
    if (count == 0) return;
    
    // The layout handles arrangement automatically with AlignCenter
    // But we can adjust spacing based on count
    int spacing = qMax(10, 400 / qMax(1, count));
    m_deviceLayout->setSpacing(spacing);
    m_deviceContainer->updateGeometry();
}
