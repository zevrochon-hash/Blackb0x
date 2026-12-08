#include "deviceicon.h"
#include <QtWidgets/QApplication>
#include <QtGui/QPixmap>
#include <QtGui/QPainter>
#include <QtGui/QColor>
#include <QtCore/QDebug>

DeviceIcon::DeviceIcon(const DeviceInfo& info, QWidget* parent) 
    : QWidget(parent), m_info(info) {
    setupUI();
    updateDisplay();
    
    setFixedSize(180, 220);
    setCursor(Qt::PointingHandCursor);
    setMouseTracking(true);
}

void DeviceIcon::setupUI() {
    m_layout = new QVBoxLayout(this);
    m_layout->setSpacing(8);
    m_layout->setContentsMargins(15, 15, 15, 15);
    m_layout->setAlignment(Qt::AlignCenter);
    
    // Image
    m_imageLabel = new QLabel(this);
    m_imageLabel->setAlignment(Qt::AlignCenter);
    m_imageLabel->setFixedSize(120, 120);
    
    // Load Apple TV icon from resources
    QPixmap pixmap(":/icons/atv-icon.png");
    if (pixmap.isNull()) {
        // Create a placeholder icon
        pixmap = QPixmap(120, 120);
        pixmap.fill(Qt::transparent);
        QPainter painter(&pixmap);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setBrush(QColor("#2196F3"));
        painter.setPen(Qt::NoPen);
        painter.drawRoundedRect(10, 10, 100, 100, 20, 20);
        painter.setPen(Qt::white);
        painter.setFont(QFont("Arial", 24, QFont::Bold));
        painter.drawText(pixmap.rect(), Qt::AlignCenter, "ATV");
    }
    m_imageLabel->setPixmap(pixmap.scaled(120, 120, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    
    // Model label
    m_modelLabel = new QLabel(this);
    m_modelLabel->setAlignment(Qt::AlignCenter);
    m_modelLabel->setStyleSheet("font-size: 13px; font-weight: bold; color: #333;");
    m_modelLabel->setWordWrap(true);
    
    // Version label
    m_versionLabel = new QLabel(this);
    m_versionLabel->setAlignment(Qt::AlignCenter);
    m_versionLabel->setStyleSheet("font-size: 11px; color: #666;");
    m_versionLabel->setWordWrap(true);
    
    // Checking indicator
    m_checkingIndicator = new QProgressBar(this);
    m_checkingIndicator->setRange(0, 0);  // Indeterminate
    m_checkingIndicator->setFixedHeight(4);
    m_checkingIndicator->setTextVisible(false);
    m_checkingIndicator->setStyleSheet(
        "QProgressBar { border: none; background: #eee; border-radius: 2px; }"
        "QProgressBar::chunk { background: #2196F3; border-radius: 2px; }"
    );
    m_checkingIndicator->hide();
    
    m_layout->addWidget(m_imageLabel, 0, Qt::AlignCenter);
    m_layout->addWidget(m_modelLabel);
    m_layout->addWidget(m_versionLabel);
    m_layout->addWidget(m_checkingIndicator);
}

void DeviceIcon::updateInfo(const DeviceInfo& info) {
    m_info = info;
    updateDisplay();
}

void DeviceIcon::setSelected(bool selected) {
    m_selected = selected;
    update();
}

void DeviceIcon::setJailbroken(bool jailbroken) {
    m_info.jailbroken = jailbroken;
    updateDisplay();
}

void DeviceIcon::setJailbreakRunning(bool running) {
    m_info.jailbreakRunning = running;
    updateDisplay();
}

void DeviceIcon::updateDisplay() {
    m_modelLabel->setText(m_info.modelString());
    
    if (m_info.mode == DeviceMode::Normal) {
        if (!m_info.version.isEmpty()) {
            m_versionLabel->setText(QString("%1 (%2)").arg(m_info.version, m_info.buildID));
        } else {
            m_versionLabel->setText("Normal Mode");
        }
        
        if (m_info.jailbroken) {
            m_versionLabel->setText(m_info.versionLabel->text() + " ✓ Jailbroken");
            if (m_info.jailbreakRunning) {
                m_versionLabel->setText(m_versionLabel->text() + " (Active)");
            }
        } else {
            m_checkingIndicator->show();
            m_checkingIndicator->setRange(0, 0);
        }
    } else if (m_info.mode == DeviceMode::DFU) {
        m_versionLabel->setText("DFU Mode");
        if (m_info.pwnedDFU == 1) m_versionLabel->setText("DFU Mode (SHAtter)");
        else if (m_info.pwnedDFU == 2) m_versionLabel->setText("DFU Mode (checkm8)");
        m_checkingIndicator->hide();
    } else if (m_info.mode == DeviceMode::Recovery) {
        m_versionLabel->setText("Recovery Mode");
        if (m_info.waitForRecovery) {
            m_versionLabel->setText("Recovery - Jailbroken");
        }
        m_checkingIndicator->hide();
    } else {
        m_versionLabel->setText(m_info.modeString());
        m_checkingIndicator->hide();
    }
}

void DeviceIcon::paintEvent(QPaintEvent* event) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    
    // Background
    QColor bgColor;
    if (m_selected) {
        bgColor = QColor("#E3F2FD");  // Light blue
    } else if (m_hovered) {
        bgColor = QColor("#F5F5F5");  // Light gray
    } else {
        bgColor = QColor("#FAFAFA");  // Very light gray
    }
    
    painter.setBrush(bgColor);
    painter.setPen(m_selected ? QColor("#2196F3") : QColor("#E0E0E0"));
    painter.drawRoundedRect(rect().adjusted(1, 1, -1, -1), 12, 12);
    
    QWidget::paintEvent(event);
}

void DeviceIcon::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        emit clicked(this);
    }
    QWidget::mousePressEvent(event);
}

void DeviceIcon::enterEvent(QEnterEvent* event) {
    m_hovered = true;
    update();
    QWidget::enterEvent(event);
}

void DeviceIcon::leaveEvent(QEvent* event) {
    m_hovered = false;
    update();
    QWidget::leaveEvent(event);
}
