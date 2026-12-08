#pragma once

#include <memory>
#include <string>
#include <mutex>

#include <QtCore/QObject>
#include <QtCore/QThread>
#include <QtCore/QMutex>
#include <QtCore/QWaitCondition>

#include "device_manager.h"
#include "patcher.h"
#include "ipsw.h"

class MainWindow;

class Blackb0x : public QObject {
    Q_OBJECT
    
public:
    static Blackb0x* instance();
    static void destroyInstance();
    
    ~Blackb0x();
    
    void setup();
    
    // Properties
    MainWindow* mainWindow() const { return m_mainWindow; }
    void setMainWindow(MainWindow* window) { m_mainWindow = window; }
    
    DeviceManager* deviceManager() const { return m_deviceManager.get(); }
    Patcher* patcher() const { return m_patcher.get(); }
    IPSWFetch* ipswFetcher() const { return m_ipswFetcher.get(); }
    
signals:
    void deviceConnected(const DeviceInfo& info);
    void deviceDisconnected(uint64_t ecid);
    void progressUpdated(int slot, int progress);
    void statusUpdated(const QString& message);
    void jailbreakFinished(bool success, const QString& message);
    
private:
    Blackb0x();
    
    static std::unique_ptr<Blackb0x> s_instance;
    static std::mutex s_mutex;
    
    MainWindow* m_mainWindow = nullptr;
    std::unique_ptr<DeviceManager> m_deviceManager;
    std::unique_ptr<Patcher> m_patcher;
    std::unique_ptr<IPSWFetch> m_ipswFetcher;
    
    // Selected device state
    uint64_t m_selectedECID = 0;
    QString m_selectedUDID;
    bool m_pwnedDFU = false;
    bool m_ignoreDisconnect = false;
    bool m_ignoreProgress = false;
    
    // Jailbreak state
    bool m_selectedDeviceJailbroken = false;
    bool m_selectedDeviceWaitForRecovery = false;
    QString m_selectedBuildID;
    
public:
    // Accessors for selected device state
    uint64_t selectedECID() const { return m_selectedECID; }
    void setSelectedECID(uint64_t ecid) { m_selectedECID = ecid; }
    
    const QString& selectedUDID() const { return m_selectedUDID; }
    void setSelectedUDID(const QString& udid) { m_selectedUDID = udid; }
    
    bool pwnedDFU() const { return m_pwnedDFU; }
    void setPwnedDFU(bool pwned) { m_pwnedDFU = pwned; }
    
    bool ignoreDisconnect() const { return m_ignoreDisconnect; }
    void setIgnoreDisconnect(bool ignore) { m_ignoreDisconnect = ignore; }
    
    bool ignoreProgress() const { return m_ignoreProgress; }
    void setIgnoreProgress(bool ignore) { m_ignoreProgress = ignore; }
    
    // Jailbreak operations
    void startJailbreak();
    void startTetheredBoot();
    void checkExploit(std::function<void(bool success)> callback);
    void downloadAndInstall(const QString& buildID);
    void downloadAndBoot(const QString& buildID);
    void componentsReady(const QStringList& components);

    DeviceInfo getSelectedDeviceInfo();
    static QString deviceModelToString(DeviceModel model);
    void parseManifestAndDownload(const QString& manifestPath, const QString& deviceModel, const QString& buildID);
};
