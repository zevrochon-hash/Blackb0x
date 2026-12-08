#include "blackb0x.h"
#include "mainwindow.h"
#include <QtCore/QThread>
#include <QtCore/QTimer>
#include <QtCore/QDebug>
#include <QtCore/QStandardPaths>
#include <QtCore/QDir>

std::unique_ptr<Blackb0x> Blackb0x::s_instance = nullptr;
std::mutex Blackb0x::s_mutex;

Blackb0x* Blackb0x::instance() {
    std::lock_guard<std::mutex> lock(s_mutex);
    if (!s_instance) {
        s_instance = std::unique_ptr<Blackb0x>(new Blackb0x());
    }
    return s_instance.get();
}

void Blackb0x::destroyInstance() {
    std::lock_guard<std::mutex> lock(s_mutex);
    s_instance.reset();
}

Blackb0x::Blackb0x() {
    m_deviceManager = std::make_unique<DeviceManager>();
    m_patcher = std::make_unique<Patcher>();
    m_ipswFetcher = std::make_unique<IPSWFetch>();
    
    // Connect device manager signals
    connect(m_deviceManager.get(), &DeviceManager::deviceConnected,
            this, &Blackb0x::deviceConnected);
    connect(m_deviceManager.get(), &DeviceManager::deviceDisconnected,
            this, &Blackb0x::deviceDisconnected);
    connect(m_deviceManager.get(), &DeviceManager::progressUpdate,
            this, [this](int progress, const QString& status) {
                emit progressUpdated(0, progress);
                emit statusUpdated(status);
            });
}

Blackb0x::~Blackb0x() = default;

void Blackb0x::setup() {
    m_deviceManager->startMonitoring();
}

void Blackb0x::startJailbreak() {
    if (m_selectedECID == 0) {
        emit statusUpdated("No device selected");
        emit jailbreakFinished(false, "No device selected");
        return;
    }
    
    emit statusUpdated("Starting jailbreak...");
    checkExploit([this](bool success) {
        if (success) {
            downloadAndInstall("10B329a");  // tvOS 8.4.1 build for ATV3,2
        } else {
            emit jailbreakFinished(false, "Exploit failed");
        }
    });
}

void Blackb0x::startTetheredBoot() {
    if (m_selectedECID == 0) {
        emit statusUpdated("No device selected");
        emit jailbreakFinished(false, "No device selected");
        return;
    }
    
    emit statusUpdated("Starting tethered boot...");
    checkExploit([this](bool success) {
        if (success) {
            // Get build ID from selected device
            // For now, use a default
            downloadAndBoot(m_selectedBuildID.isEmpty() ? "10B329a" : m_selectedBuildID);
        } else {
            emit jailbreakFinished(false, "Exploit failed");
        }
    });
}

void Blackb0x::checkExploit(std::function<void(bool success)> callback) {
    if (m_pwnedDFU) {
        callback(true);
        return;
    }
    
    // Run exploit in background thread
    QThread* thread = QThread::create([this, callback]() {
        DeviceInfo info = getSelectedDeviceInfo();
        
        bool success = false;
        if (info.model == DeviceModel::AppleTV2_1) {
            // Use SHAtter for Apple TV 2
            emit statusUpdated("Exploiting with SHAtter...");
            success = DeviceManager::runSHAtter(m_selectedECID, 
                [this](int progress, const QString& status) {
                    emit progressUpdated(1, progress);
                    emit statusUpdated(status);
                }) == 1;
        } else if (info.model == DeviceModel::AppleTV3_1) {
            // Apple TV 3,1 needs checkm8-A5 via Arduino
            emit statusUpdated("Apple TV 3,1 requires checkm8-A5 via Arduino");
            success = false;
        } else if (info.model == DeviceModel::AppleTV3_2) {
            // Use checkm8 for Apple TV 3,2
            emit statusUpdated("Exploiting with checkm8...");
            success = DeviceManager::runCheckm8(m_selectedECID,
                [this](int progress, const QString& status) {
                    emit progressUpdated(1, progress);
                    emit statusUpdated(status);
                }) == 1;
        }
        
        QMetaObject::invokeMethod(this, [this, callback, success]() {
            callback(success);
        }, Qt::QueuedConnection);
    });
    thread->start();
}

void Blackb0x::downloadAndInstall(const QString& buildID) {
    emit statusUpdated("Retrieving firmware information...");
    
    DeviceInfo info = getSelectedDeviceInfo();
    QString deviceModel = deviceModelToString(info.model);
    
    m_ipswFetcher->firmwareForDevice(deviceModel, buildID, [this, deviceModel, buildID](const QString& firmwareURL) {
        if (firmwareURL.isEmpty()) {
            emit statusUpdated("Failed to get firmware URL");
            emit jailbreakFinished(false, "Failed to get firmware URL");
            return;
        }
        
        emit statusUpdated("Downloading firmware components...");
        m_ipswFetcher->loadIPSW(firmwareURL);
        
        // Download required components
        QStringList components = {"iBSS", "iBEC", "kernelcache", "DeviceTree", "RestoreRamdisk"};
        // Note: In reality, we need to parse BuildManifest.plist first to get exact paths
        // For now, we'll use placeholder logic
        
        m_ipswFetcher->downloadComponent("BuildManifest.plist", [this, deviceModel, buildID](const QString& manifestPath, int slot) {
            // Parse manifest and download components
            parseManifestAndDownload(manifestPath, deviceModel, buildID);
        });
    });
}

void Blackb0x::downloadAndBoot(const QString& buildID) {
    emit statusUpdated("Retrieving firmware information...");
    
    DeviceInfo info = getSelectedDeviceInfo();
    QString deviceModel = deviceModelToString(info.model);
    
    m_ipswFetcher->firmwareForDevice(deviceModel, buildID, [this, deviceModel, buildID](const QString& firmwareURL) {
        if (firmwareURL.isEmpty()) {
            emit statusUpdated("Failed to get firmware URL");
            emit jailbreakFinished(false, "Failed to get firmware URL");
            return;
        }
        
        m_patcher->setOnlyBootComponents(true);
        
        emit statusUpdated("Downloading firmware components...");
        m_ipswFetcher->loadIPSW(firmwareURL);
        
        m_ipswFetcher->downloadComponent("BuildManifest.plist", [this, deviceModel, buildID](const QString& manifestPath, int slot) {
            parseManifestAndDownload(manifestPath, deviceModel, buildID);
        });
    });
}

void Blackb0x::parseManifestAndDownload(const QString& manifestPath, const QString& deviceModel, const QString& buildID) {
    // In a real implementation, parse the BuildManifest.plist to get component paths
    // For now, we'll use the IPSWDownloader to download components by name
    
    // This is a simplified version - the real implementation needs to parse the plist
    // and download the exact component paths
    
    // For now, trigger the patcher with dummy paths - the actual implementation
    // would download the components first
    emit statusUpdated("Parsing firmware manifest...");
    
    // The actual component download happens via IPSWFetch::downloadComponent
    // which calls the callback with the downloaded file path
    // Then we call patcher->setIBSSPath(path), etc.
}

void Blackb0x::componentsReady(const QStringList& components) {
    // Components order: [iBSS, iBEC_downgrade, iBEC_boot, kernel, ramdisk, deviceTree]
    if (components.size() < 6) {
        emit jailbreakFinished(false, "Not all components ready");
        return;
    }
    
    m_ignoreDisconnect = true;
    emit statusUpdated("Sending components to device...");
    emit progressUpdated(1, 0);
    
    QThread* thread = QThread::create([this, components]() {
        DeviceManager* dm = m_deviceManager.get();
        
        // Send iBSS
        emit progressUpdated(1, 10);
        int ret = dm->sendiBSS(m_selectedECID, components[0]);
        if (ret != 0) {
            QMetaObject::invokeMethod(this, [this]() {
                emit statusUpdated("Failed to send iBSS, please re-enter DFU");
                m_ignoreDisconnect = false;
                emit jailbreakFinished(false, "Failed to send iBSS");
            }, Qt::QueuedConnection);
            return;
        }
        
        // Send iBEC
        emit progressUpdated(1, 30);
        int iBECIndex = m_selectedDeviceJailbroken ? 2 : 1;
        ret = dm->sendiBEC(m_selectedECID, components[iBECIndex]);
        if (ret != 0) {
            QMetaObject::invokeMethod(this, [this]() {
                emit statusUpdated("Failed to send iBEC");
                m_ignoreDisconnect = false;
                emit jailbreakFinished(false, "Failed to send iBEC");
            }, Qt::QueuedConnection);
            return;
        }
        
        // Send DeviceTree
        emit progressUpdated(1, 50);
        ret = dm->sendDeviceTree(m_selectedECID, components[5]);
        if (ret != 0) {
            QMetaObject::invokeMethod(this, [this]() {
                emit statusUpdated("Failed to send DeviceTree");
                m_ignoreDisconnect = false;
                emit jailbreakFinished(false, "Failed to send DeviceTree");
            }, Qt::QueuedConnection);
            return;
        }
        
        // Send Ramdisk (only for full jailbreak)
        if (!m_selectedDeviceJailbroken) {
            emit progressUpdated(1, 70);
            ret = dm->sendRamdisk(m_selectedECID, components[4]);
            if (ret != 0) {
                QMetaObject::invokeMethod(this, [this]() {
                    emit statusUpdated("Failed to send Ramdisk");
                    m_ignoreDisconnect = false;
                    emit jailbreakFinished(false, "Failed to send Ramdisk");
                }, Qt::QueuedConnection);
                return;
            }
        }
        
        // Send KernelCache
        emit progressUpdated(1, 90);
        ret = dm->sendKernelCache(m_selectedECID, components[3]);
        if (ret != 0) {
            QMetaObject::invokeMethod(this, [this]() {
                emit statusUpdated("Failed to send KernelCache");
                m_ignoreDisconnect = false;
                emit jailbreakFinished(false, "Failed to send KernelCache");
            }, Qt::QueuedConnection);
            return;
        }
        
        // Success!
        m_selectedDeviceJailbroken = true;
        m_selectedDeviceWaitForRecovery = true;
        m_ignoreDisconnect = false;
        
        QMetaObject::invokeMethod(this, [this]() {
            emit statusUpdated(m_selectedDeviceJailbroken ? 
                "Waiting for Apple TV to boot..." : 
                "Waiting for Apple TV to reboot...");
            emit progressUpdated(1, 100);
            
            // Show completion dialog
            emit jailbreakFinished(true, m_selectedDeviceJailbroken ? 
                "Jailbreak installed! Connect to TV and wait for Kodi." : 
                "Tethered boot complete!");
        }, Qt::QueuedConnection);
    });
    thread->start();
}

DeviceInfo Blackb0x::getSelectedDeviceInfo() {
    // In a real implementation, this would track the selected device
    // For now, return a default based on model detection
    DeviceInfo info;
    info.ecid = m_selectedECID;
    info.udid = m_selectedUDID;
    // Model would be determined from device detection
    return info;
}

QString Blackb0x::deviceModelToString(DeviceModel model) {
    switch (model) {
        case DeviceModel::AppleTV2_1: return "AppleTV2,1";
        case DeviceModel::AppleTV3_1: return "AppleTV3,1";
        case DeviceModel::AppleTV3_2: return "AppleTV3,2";
        default: return "AppleTV3,2";
    }
}


// Member variables are now defined in the header as instance members
