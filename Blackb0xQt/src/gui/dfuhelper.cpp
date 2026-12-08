#include "dfuhelper.h"
#include <QtWidgets/QApplication>
#include <QtGui/QPixmap>
#include <QtGui/QPainter>
#include <QtGui/QColor>

DFUHelper::DFUHelper(QWidget* parent) : QDialog(parent) {
    setupUI();
    
    setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint);
    setAttribute(Qt::WA_TranslucentBackground);
    setFixedSize(550, 380);
}

void DFUHelper::setupUI() {
    // Main layout with transparent background
    QVBoxLayout* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    
    // Container widget with rounded corners
    QWidget* container = new QWidget(this);
    container->setObjectName("container");
    container->setStyleSheet(
        "#container { background: #1e1e1e; border-radius: 16px; }"
        "QLabel { color: white; }"
        "QPushButton { background: #333; color: white; border: none; border-radius: 6px; "
        "padding: 10px 20px; font-size: 14px; }"
        "QPushButton:hover { background: #444; }"
        "QPushButton:pressed { background: #555; }"
        "QProgressBar { border: none; background: #333; border-radius: 4px; height: 8px; }"
        "QProgressBar::chunk { background: #2196F3; border-radius: 4px; }"
    );
    
    QVBoxLayout* containerLayout = new QVBoxLayout(container);
    containerLayout->setSpacing(20);
    containerLayout->setContentsMargins(30, 30, 30, 30);
    
    // Remote image
    m_remoteImage = new QLabel(container);
    m_remoteImage->setAlignment(Qt::AlignCenter);
    m_remoteImage->setFixedSize(200, 80);
    
    // Load remote image from resources
    QPixmap remotePixmap(":/icons/remote.png");
    if (remotePixmap.isNull()) {
        // Create placeholder
        remotePixmap = QPixmap(200, 80);
        remotePixmap.fill(Qt::transparent);
        QPainter painter(&remotePixmap);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setBrush(QColor("#444"));
        painter.setPen(QColor("#666"));
        painter.drawRoundedRect(20, 10, 160, 60, 30, 30);
        painter.setPen(Qt::white);
        painter.setFont(QFont("Arial", 10));
        painter.drawText(remotePixmap.rect(), Qt::AlignCenter, "Apple TV Remote");
    }
    m_remoteImage->setPixmap(remotePixmap.scaled(200, 80, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    
    // Title
    QLabel* titleLabel = new QLabel("Enter DFU Mode", container);
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setStyleSheet("font-size: 22px; font-weight: bold; color: white;");
    
    // Instructions
    m_instructionsLabel = new QLabel(container);
    m_instructionsLabel->setAlignment(Qt::AlignCenter);
    m_instructionsLabel->setWordWrap(true);
    m_instructionsLabel->setStyleSheet("font-size: 14px; color: #ccc; line-height: 1.5;");
    m_instructionsLabel->setText(
        "To enter DFU mode:\n\n"
        "1. Connect Apple TV via USB\n"
        "2. Hold MENU + DOWN buttons\n"
        "3. Keep holding until LED flashes rapidly\n"
        "4. Release buttons"
    );
    
    // Progress bar
    m_progressBar = new QProgressBar(container);
    m_progressBar->setRange(0, 0);  // Indeterminate
    m_progressBar->setFixedHeight(6);
    m_progressBar->hide();
    
    // Cancel button
    m_cancelButton = new QPushButton("Cancel", container);
    m_cancelButton->setFixedWidth(120);
    connect(m_cancelButton, &QPushButton::clicked, this, [this]() {
        emit cancelled();
        close();
    });
    
    containerLayout->addWidget(m_remoteImage, 0, Qt::AlignCenter);
    containerLayout->addWidget(titleLabel);
    containerLayout->addWidget(m_instructionsLabel);
    containerLayout->addWidget(m_progressBar);
    containerLayout->addWidget(m_cancelButton, 0, Qt::AlignCenter);
    
    mainLayout->addWidget(container);
}

void DFUHelper::setInstructions(const QString& text) {
    m_instructionsLabel->setText(text);
}

void DFUHelper::setProgressVisible(bool visible) {
    m_progressBar->setVisible(visible);
}

void DFUHelper::setProgressValue(int value) {
    if (value >= 0) {
        m_progressBar->setRange(0, 100);
        m_progressBar->setValue(value);
    } else {
        m_progressBar->setRange(0, 0);  // Indeterminate
    }
}

void DFUHelper::closeEvent(QCloseEvent* event) {
    emit closed();
    QDialog::closeEvent(event);
}
