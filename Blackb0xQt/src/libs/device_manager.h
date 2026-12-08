#pragma once

#include <QtCore/QObject>
#include <QtCore/QString>
#include <QtCore/QList>
#include <QtCore/QMutex>
#include <QtCore/QThread>
#include <functional>
#include <memory>
#include <cstdint>

// Use libirecovery and libimobiledevice types from system headers
#include <libirecovery.h>
#include <libimobiledevice/libimobiledevice.h>
#include <libimobiledevice/lockdown.h>
#include <libimobiledevice/afc.h>

enum class DeviceMode {
    Unknown,
    Normal,
    DFU,
    Recovery,
    WTF
};

enum class DeviceModel {
    Unknown,
    AppleTV2_1,   // A1378
    AppleTV3_1,   // A1427
    AppleTV3_2    // A1469
};

struct DeviceInfo {
    DeviceModel model = DeviceModel::Unknown;
    DeviceMode mode = DeviceMode::Unknown;
    QString version;
    QString buildID;
    uint64_t ecid = 0;
    QString udid;
    int pwnedDFU = 0;  // 0 = none, 1 = SHAtter, 2 = checkm8
    
    // Jailbreak state
    bool jailbroken = false;
    bool jailbreakRunning = false;
    bool didTetheredBoot = false;
    bool needsPostInstall = true;
    bool waitForRecovery = false;
    
    QString modelString() const;
    QString modeString() const;
};

class DeviceManager : public QObject {
    Q_OBJECT
    
public:
    explicit DeviceManager(QObject* parent = nullptr);
    ~DeviceManager();
    
    void startMonitoring();
    void stopMonitoring();
    
    // Exploit functions
    static int runSHAtter(uint64_t ecid, std::function<void(int progress, const QString& status)> progressCallback);
    static int runCheckm8(uint64_t ecid, std::function<void(int progress, const QString& status)> progressCallback);
    
    // iRecovery functions
    static irecv_client_t getClient(uint64_t ecid);
    int sendCommand(uint64_t ecid, const QString& command);
    
    // Component sending
    int sendiBSS(uint64_t ecid, const QString& path);
    int sendiBEC(uint64_t ecid, const QString& path);
    int sendRamdisk(uint64_t ecid, const QString& path);
    int sendKernelCache(uint64_t ecid, const QString& path);
    int sendDeviceTree(uint64_t ecid, const QString& path);
    
    // Special ATV3,2 booting
    int sendiBSS_ATV32(uint64_t ecid, const QString& path);
    int sendiBSS_ATV31(uint64_t ecid, const QString& path);
    
    // Jailbreak detection
    int checkJailbreak(const QString& udid);
    int checkJailbreakRunning(const QString& udid);
    
    // Device info retrieval
    static DeviceInfo getDeviceInfo(const QString& udid);

    // Internal helpers (also used by DeviceInfo)
    static DeviceMode modeFromInt(int mode);
    static DeviceModel modelFromString(const QString& productType);
    static QString modeToString(DeviceMode mode);
    
signals:
    void deviceConnected(const DeviceInfo& info);
    void deviceDisconnected(uint64_t ecid);
    void deviceChanged(const DeviceInfo& info);
    void progressUpdate(int progress, const QString& status);
    
private:
    // libirecovery callbacks
    static void deviceEventCallback(const irecv_device_event_t* event, void* userData);
    static void ideviceEventCallback(const idevice_event_t* event, void* userData);
    static int progressCallback(irecv_client_t client, const irecv_event_t* event);
    
    irecv_device_event_context_t m_deviceEventContext = nullptr;
    bool m_monitoring = false;
    
    // Thread for monitoring
    QThread* m_monitorThread = nullptr;
    
    friend class Blackb0x;
};
