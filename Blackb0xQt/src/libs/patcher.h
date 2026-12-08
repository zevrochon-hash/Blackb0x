#pragma once

#include <QtCore/QObject>
#include <QtCore/QString>
#include <QtCore/QStringList>
#include <QtCore/QMap>
#include <functional>
#include <memory>

#include "ipsw.h"

class Patcher : public QObject {
    Q_OBJECT
    
public:
    explicit Patcher(QObject* parent = nullptr);
    ~Patcher();
    
    // Configuration
    void setOnlyBootComponents(bool onlyBoot) { m_onlyBootComponents = onlyBoot; }
    bool onlyBootComponents() const { return m_onlyBootComponents; }
    
    // Load keys for device/firmware
    void loadKeysForDevice(const QString& deviceID, const QString& buildID);
    
    // Set component paths (triggers async patching)
    void setIBSSPath(const QString& path);
    void setIBECPath(const QString& path);
    void setKernelPath(const QString& path);
    void setRamdiskPath(const QString& path);
    void setDeviceTreePath(const QString& path);
    
    // Get patched component paths
    QStringList outputPaths() const { return m_outputPaths; }
    
    // Signals
signals:
    void patchingStarted(const QString& component);
    void patchingProgress(const QString& component, int progress);
    void patchingFinished(const QString& component, bool success, const QString& outputPath);
    void allComponentsReady(const QStringList& paths);
    void errorOccurred(const QString& message);
    
private:
    // Patching functions
    int patchiBSS(const QString& path);
    int patchiBEC(const QString& path, const QString& flags = "", bool ticket = true);
    int patchKernel(const QString& path);
    int patchRamdisk(const QString& path, bool ssh = false);
    
    // Helper functions
    QString getRealVersion(const QString& version);
    QString versionString(const QString& path);
    QString decryptedPath(const QString& path);
    QString patchedPath(const QString& path);
    QString outputPath(const QString& path);
    QString patchedDMGPath(const QString& path);
    QString decryptedDMGPath(const QString& path);
    QString downgradePath(const QString& path);
    QString prebootPath(const QString& path);
    
    // Key accessors
    QString iv(const QString& imageName);
    QString key(const QString& imageName);
    
    // Move files from bundle/resources to ramdisk
    void moveFileFromBundle(const QString& fileName, const QString& fileType);
    int runCommand(const QString& cmd, const QStringList& args);
    
    // Check if all components are ready
    void checkPatchingComplete();
    
    // Member variables
    bool m_onlyBootComponents = false;
    std::unique_ptr<IPSWDownloader> m_ipswDownloader;
    QMap<QString, QStringList> m_keys;  // imageName -> [iv, key]
    
    QString m_iBSSPath;
    QString m_iBECPath;
    QString m_kernelPath;
    QString m_ramdiskPath;
    QString m_deviceTreePath;
    
    QStringList m_outputPaths;  // [iBSS, iBEC_downgrade, iBEC_boot, kernel, ramdisk, deviceTree]
    
    // Component readiness flags
    bool m_iBSSReady = false;
    bool m_iBECReady = false;
    bool m_kernelReady = false;
    bool m_ramdiskReady = false;
    bool m_deviceTreeReady = false;
};
