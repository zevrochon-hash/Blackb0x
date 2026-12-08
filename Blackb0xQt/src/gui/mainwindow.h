#pragma once

#include <QtWidgets/QMainWindow>
#include <QtWidgets/QProgressBar>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QVBoxLayout>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QScrollArea>
#include <QtWidgets/QWidget>
#include <QtCore/QTimer>
#include <QtCore/QMap>
#include <memory>

#include "blackb0x.h"
#include "device_manager.h"
#include "deviceicon.h"

class DFUHelper;

class MainWindow : public QMainWindow {
    Q_OBJECT
    
public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow();
    
    void setSelectedDevice(DeviceIcon* icon);
    void refreshInterface();
    void updateStatus(const QString& message);
    void updateProgress(int slot, int progress);
    
signals:
    void jailbreakRequested();
    void tetheredBootRequested();
    
private slots:
    void onJailbreakClicked();
    void onTetheredBootClicked();
    void onDeviceConnected(const DeviceInfo& info);
    void onDeviceDisconnected(uint64_t ecid);
    void onProgressUpdated(int slot, int progress);
    void onStatusUpdated(const QString& message);
    void onJailbreakFinished(bool success, const QString& message);
    void showDFUHelper();
    void hideDFUHelper();
    
private:
    void setupUI();
    void arrangeIcons();
    void createDFUHelper();
    
    // UI Components
    QWidget* m_centralWidget;
    QVBoxLayout* m_mainLayout;
    
    // Device selection area
    QScrollArea* m_deviceScrollArea;
    QWidget* m_deviceContainer;
    QHBoxLayout* m_deviceLayout;
    
    // Status area
    QLabel* m_statusLabel;
    QLabel* m_instructionLabel;
    
    // Progress bars
    QMap<int, QProgressBar*> m_progressBars;
    QMap<int, QLabel*> m_progressLabels;
    
    // Buttons
    QPushButton* m_jailbreakButton;
    QPushButton* m_tetheredBootButton;
    
    // DFU Helper
    DFUHelper* m_dfuHelper;
    
    // State
    DeviceIcon* m_selectedDevice = nullptr;
    QMap<uint64_t, DeviceIcon*> m_deviceIcons;
    bool m_ignoreDisconnect = false;
    
    // Blackb0x core
    Blackb0x* m_blackb0x;
};
