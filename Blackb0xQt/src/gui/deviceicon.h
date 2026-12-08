#pragma once

#include <QtWidgets/QWidget>
#include <QtWidgets/QLabel>
#include <QtWidgets/QProgressBar>
#include <QtWidgets/QVBoxLayout>
#include <QtGui/QPixmap>
#include <QtGui/QPainter>
#include <QtGui/QPaintEvent>
#include <QtGui/QMouseEvent>

#include "device_manager.h"

class DeviceIcon : public QWidget {
    Q_OBJECT
    
public:
    explicit DeviceIcon(const DeviceInfo& info, QWidget* parent = nullptr);
    ~DeviceIcon() = default;
    
    void updateInfo(const DeviceInfo& info);
    void setSelected(bool selected);
    void setJailbroken(bool jailbroken);
    void setJailbreakRunning(bool running);
    
    uint64_t ecid() const { return m_info.ecid; }
    QString udid() const { return m_info.udid; }
    int pwnedDFU() const { return m_info.pwnedDFU; }
    const DeviceInfo& deviceInfo() const { return m_info; }
    
signals:
    void clicked(DeviceIcon* icon);
    
protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void enterEvent(QEnterEvent* event) override;
    void leaveEvent(QEvent* event) override;
    
private:
    void setupUI();
    void updateDisplay();
    
    DeviceInfo m_info;
    bool m_selected = false;
    bool m_hovered = false;
    
    QLabel* m_imageLabel;
    QLabel* m_modelLabel;
    QLabel* m_versionLabel;
    QProgressBar* m_checkingIndicator;
    QVBoxLayout* m_layout;
};
