#include "patcher.h"
#include "ipsw.h"
#include "ipsw_downloader.h"
#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QFileInfo>
#include <QtCore/QStandardPaths>
#include <QtCore/QProcess>
#include <QtCore/QDebug>
#include <QtCore/QThread>
#include <QtCore/QCoreApplication>
#include <libiboot32patcher.h>
#include <CBPatcher.h>
#include <xpwntool.h>

Patcher::Patcher(QObject* parent) : QObject(parent) {
    m_ipswDownloader = std::make_unique<IPSWDownloader>();
    m_outputPaths = {"", "", "", "", "", ""};  // iBSS, iBEC_downgrade, iBEC_boot, kernel, ramdisk, deviceTree
}

Patcher::~Patcher() = default;

void Patcher::loadKeysForDevice(const QString& deviceID, const QString& buildID) {
    // In a real implementation, this would fetch keys from a keys database
    // For now, we'll use a placeholder that loads from resources
    IPSWFetch fetcher;
    m_keys = fetcher.keysForDevice(deviceID, buildID);
    
    // Trigger patching for already-set paths
    if (!m_iBSSPath.isEmpty()) patchiBSS(m_iBSSPath);
    if (!m_iBECPath.isEmpty()) patchiBEC(m_iBECPath);
    if (!m_kernelPath.isEmpty()) patchKernel(m_kernelPath);
    if (!m_ramdiskPath.isEmpty()) patchRamdisk(m_ramdiskPath);
}

void Patcher::setIBSSPath(const QString& path) {
    m_iBSSPath = path;
    if (!m_keys.isEmpty()) {
        QThread* thread = QThread::create([this, path]() {
            patchiBSS(path);
        });
        thread->start();
    }
}

void Patcher::setIBECPath(const QString& path) {
    m_iBECPath = path;
    if (!m_keys.isEmpty()) {
        QThread* thread = QThread::create([this, path]() {
            // Check if it's an older firmware (4.x)
            if (path.contains("/4.")) {
                patchiBEC(path, "", false);
            } else {
                patchiBEC(path);
            }
        });
        thread->start();
    }
}

void Patcher::setKernelPath(const QString& path) {
    m_kernelPath = path;
    if (!m_keys.isEmpty()) {
        QThread* thread = QThread::create([this, path]() {
            patchKernel(path);
        });
        thread->start();
    }
}

void Patcher::setRamdiskPath(const QString& path) {
    m_ramdiskPath = path;
    if (!m_keys.isEmpty()) {
        QThread* thread = QThread::create([this, path]() {
            patchRamdisk(path);
        });
        thread->start();
    }
}

void Patcher::setDeviceTreePath(const QString& path) {
    m_deviceTreePath = path;
    m_outputPaths[5] = path;
    m_deviceTreeReady = true;
    checkPatchingComplete();
}

int Patcher::patchiBSS(const QString& path) {
    emit patchingStarted("iBSS");
    
    QString decrypted = decryptedPath(path);
    QString patched = patchedPath(path);
    QString output = outputPath(path);
    
    // Decrypt
    emit patchingProgress("iBSS", 10);
    char* input_c = strdup(path.toUtf8().constData());
    char* decrypted_c = strdup(decrypted.toUtf8().constData());
    char* output_c = strdup(output.toUtf8().constData());
    char* key_c = strdup(key("iBSS").toUtf8().constData());
    char* iv_c = strdup(iv("iBSS").toUtf8().constData());
    
    int ret = decrypt(input_c, decrypted_c, key_c, iv_c, "FALSE", nullptr);
    free(input_c);
    if (ret != 0) {
        free(decrypted_c); free(output_c); free(key_c); free(iv_c);
        emit errorOccurred("Failed to decrypt iBSS");
        return -1;
    }
    
    // Patch
    emit patchingProgress("iBSS", 50);
    char* decrypted_c2 = strdup(decrypted.toUtf8().constData());
    char* patched_c = strdup(patched.toUtf8().constData());
    ret = iBootPatcher(decrypted_c2, patched_c, nullptr, "TRUE", "FALSE", "FALSE", "FALSE");
    free(decrypted_c2);
    if (ret != 0) {
        free(patched_c); free(output_c); free(key_c); free(iv_c);
        emit errorOccurred("Failed to patch iBSS");
        return -1;
    }
    
    // Re-encrypt
    emit patchingProgress("iBSS", 90);
    char* patched_c2 = strdup(patched.toUtf8().constData());
    char* path_c = strdup(path.toUtf8().constData());
    ret = decrypt(patched_c2, output_c, key_c, iv_c, "FALSE", path_c);
    free(patched_c2); free(path_c); free(key_c); free(iv_c);
    if (ret != 0) {
        free(output_c);
        emit errorOccurred("Failed to re-encrypt iBSS");
        return -1;
    }
    
    // Cleanup
    QFile::remove(decrypted);
    QFile::remove(patched);
    
    // For Apple TV 3, use patched directly; for Apple TV 2, use re-encrypted
    if (path.contains("j33i") || path.contains("j33ap")) {
        m_outputPaths[0] = patched;  // Will be moved after re-encrypt
        QFile::remove(output);
        m_outputPaths[0] = patched;
    } else {
        m_outputPaths[0] = output;
        QFile::remove(patched);
    }
    
    m_iBSSReady = true;
    emit patchingFinished("iBSS", true, m_outputPaths[0]);
    emit patchingProgress("iBSS", 100);
    checkPatchingComplete();
    
    return 1;
}

int Patcher::patchiBEC(const QString& path, const QString& flags, bool ticket) {
    emit patchingStarted("iBEC");
    
    QString decrypted = decryptedPath(path);
    QString patched = patchedPath(path);
    QString preboot = prebootPath(path);
    QString downgrade = downgradePath(path);
    QString output = outputPath(path);
    
    // Decrypt
    emit patchingProgress("iBEC", 10);
    char* input_c = strdup(path.toUtf8().constData());
    char* decrypted_c = strdup(decrypted.toUtf8().constData());
    char* patched_c = strdup(patched.toUtf8().constData());
    char* preboot_c = strdup(preboot.toUtf8().constData());
    char* downgrade_c = strdup(downgrade.toUtf8().constData());
    char* output_c = strdup(output.toUtf8().constData());
    char* key_c = strdup(key("iBEC").toUtf8().constData());
    char* iv_c = strdup(iv("iBEC").toUtf8().constData());
    char* path_c = strdup(path.toUtf8().constData());
    
    int ret = decrypt(input_c, decrypted_c, key_c, iv_c, "FALSE", nullptr);
    free(input_c);
    if (ret != 0) {
        free(decrypted_c); free(patched_c); free(preboot_c); free(downgrade_c); free(output_c); free(key_c); free(iv_c); free(path_c);
        emit errorOccurred("Failed to decrypt iBEC");
        return -1;
    }
    
    const char* args1 = "rd=md0 amfi=0xff cs_enforcement_disable=1 pio-error=0";
    const char* args2 = "amfi=0xff cs_enforcement_disable=1 pio-error=0 amfi_get_out_of_my_way=1 cs_enforcement_disable=1";
    const char* t = ticket ? "TRUE" : "FALSE";
    
    // Patch for downgrade (ramdisk)
    emit patchingProgress("iBEC", 30);
    char* decrypted_c2 = strdup(decrypted.toUtf8().constData());
    char* patched_c2 = strdup(patched.toUtf8().constData());
    ret = iBootPatcher(decrypted_c2, patched_c2, args1, "TRUE", "FALSE", "TRUE", "TRUE");
    free(decrypted_c2);
    if (ret != 0) {
        free(patched_c2); free(preboot_c); free(downgrade_c); free(output_c); free(key_c); free(iv_c); free(path_c);
        emit errorOccurred("Failed to patch iBEC (downgrade)");
        return -1;
    }
    
    // Patch for boot
    emit patchingProgress("iBEC", 60);
    char* preboot_c2 = strdup(preboot.toUtf8().constData());
    ret = iBootPatcher(decrypted_c, preboot_c2, args2, "TRUE", "FALSE", "TRUE", "TRUE");
    free(preboot_c2);
    if (ret != 0) {
        free(preboot_c); free(downgrade_c); free(output_c); free(key_c); free(iv_c); free(path_c);
        emit errorOccurred("Failed to patch iBEC (boot)");
        return -1;
    }
    
    // Re-encrypt both
    emit patchingProgress("iBEC", 80);
    patched_c2 = strdup(patched.toUtf8().constData());
    ret = decrypt(patched_c2, downgrade_c, key_c, iv_c, "FALSE", path_c);
    free(patched_c2);
    if (ret != 0) {
        free(preboot_c); free(downgrade_c); free(output_c); free(key_c); free(iv_c); free(path_c);
        emit errorOccurred("Failed to re-encrypt iBEC (downgrade)");
        return -1;
    }
    
    char* preboot_c3 = strdup(preboot.toUtf8().constData());
    ret = decrypt(preboot_c, output_c, key_c, iv_c, "FALSE", path_c);
    free(preboot_c3);
    if (ret != 0) {
        free(preboot_c); free(downgrade_c); free(output_c); free(key_c); free(iv_c); free(path_c);
        emit errorOccurred("Failed to re-encrypt iBEC (boot)");
        return -1;
    }
    
    // Cleanup
    QFile::remove(decrypted);
    QFile::remove(patched);
    QFile::remove(preboot);
    
    m_outputPaths[1] = downgrade;  // iBEC for ramdisk
    m_outputPaths[2] = output;     // iBEC for boot
    
    m_iBECReady = true;
    emit patchingFinished("iBEC", true, output);
    emit patchingProgress("iBEC", 100);
    checkPatchingComplete();
    
    free(decrypted_c); free(patched_c); free(preboot_c); free(downgrade_c); free(output_c); free(key_c); free(iv_c); free(path_c);
    return 1;
}

int Patcher::patchKernel(const QString& path) {
    emit patchingStarted("KernelCache");
    
    QString decrypted = decryptedPath(path);
    QString patched = patchedPath(path);
    QString output = outputPath(path);
    
    // Get real version for kernel patching
    QString internalFirmware = versionString(path);
    if (path.contains("AppleTV")) {
        internalFirmware = getRealVersion(internalFirmware);
    }
    
    qDebug() << "Patching kernel for version:" << internalFirmware;
    
    // Decrypt
    emit patchingProgress("KernelCache", 10);
    char* input_c = strdup(path.toUtf8().constData());
    char* decrypted_c = strdup(decrypted.toUtf8().constData());
    char* output_c = strdup(output.toUtf8().constData());
    char* key_c = strdup(key("Kernelcache").toUtf8().constData());
    char* iv_c = strdup(iv("Kernelcache").toUtf8().constData());
    
    int ret = decrypt(input_c, decrypted_c, key_c, iv_c, "FALSE", nullptr);
    free(input_c);
    if (ret != 0) {
        free(decrypted_c); free(output_c); free(key_c); free(iv_c);
        emit errorOccurred("Failed to decrypt kernelcache");
        return -1;
    }
    
    // Patch kernel
    emit patchingProgress("KernelCache", 50);
    char* decrypted_c2 = strdup(decrypted.toUtf8().constData());
    char* patched_c = strdup(patched.toUtf8().constData());
    char* firmware_c = strdup(internalFirmware.toUtf8().constData());
    ret = patch_kernel(decrypted_c2, patched_c, firmware_c);
    free(decrypted_c2); free(firmware_c);
    if (ret != 0) {
        free(patched_c);
        emit errorOccurred("Failed to patch kernelcache");
        return -1;
    }
    
    // Re-encrypt
    emit patchingProgress("KernelCache", 90);
    char* patched_c2 = strdup(patched.toUtf8().constData());
    char* path_c = strdup(path.toUtf8().constData());
    ret = decrypt(patched_c2, output_c, key_c, iv_c, "FALSE", path_c);
    free(patched_c2); free(path_c); free(key_c); free(iv_c);
    if (ret != 0) {
        emit errorOccurred("Failed to re-encrypt kernelcache");
        return -1;
    }
    
    // Cleanup
    QFile::remove(decrypted);
    QFile::remove(patched);
    
    m_outputPaths[3] = output;
    m_kernelReady = true;
    emit patchingFinished("KernelCache", true, output);
    emit patchingProgress("KernelCache", 100);
    checkPatchingComplete();
    
    return 1;
}

int Patcher::patchRamdisk(const QString& path, bool ssh) {
    emit patchingStarted("Ramdisk");
    
    QString decryptedDMG = decryptedDMGPath(path);
    QString patchedDMG = patchedDMGPath(path);
    
    // Decrypt
    emit patchingProgress("Ramdisk", 5);
    char* input_c = strdup(path.toUtf8().constData());
    char* decrypted_c = strdup(decryptedDMG.toUtf8().constData());
    char* key_c = strdup(key("RestoreRamdisk").toUtf8().constData());
    char* iv_c = strdup(iv("RestoreRamdisk").toUtf8().constData());
    
    int ret = decrypt(input_c, decrypted_c, key_c, iv_c, "FALSE", nullptr);
    free(input_c);
    if (ret != 0) {
        free(decrypted_c); free(key_c); free(iv_c);
        emit errorOccurred("Failed to decrypt ramdisk");
        return -1;
    }
    
    // Mount and modify ramdisk
    QString mountPoint = "/tmp/blackb0x_ramdisk/";
    QString ramdiskPath = decryptedDMG;
    
    // For older Apple TV OS, recreate ramdisk
    if (path.contains("AppleTV2,1_4.")) {
        runCommand("/usr/bin/hdiutil", {"attach", "-mountpoint", mountPoint, ramdiskPath});
        runCommand("/usr/bin/hdiutil", {"create", "/tmp/Ramdisk.dmg", "-volname", "Ramdisk", 
                                        "-srcfolder", mountPoint, "-format", "UDRW", "-layout", "NONE"});
        runCommand("/usr/bin/hdiutil", {"detach", mountPoint});
        QFile::remove(ramdiskPath);
        QFile::rename("/tmp/Ramdisk.dmg", ramdiskPath);
    }
    
    // Resize ramdisk
    QString rdSize = ssh ? "40MB" : "60MB";
    emit patchingProgress("Ramdisk", 15);
    if (!runCommand("/usr/bin/hdiutil", {"resize", "-size", rdSize, ramdiskPath})) {
        emit errorOccurred("Failed to resize ramdisk");
        return -1;
    }
    
    // Mount
    emit patchingProgress("Ramdisk", 20);
    if (!runCommand("/usr/bin/hdiutil", {"attach", "-mountpoint", mountPoint, ramdiskPath})) {
        emit errorOccurred("Failed to mount ramdisk");
        return -1;
    }
    
    // Extract SSH
    QString sshPath = QCoreApplication::applicationDirPath() + "/resources/ssh.tar";
    emit patchingProgress("Ramdisk", 30);
    if (!runCommand("/usr/bin/tar", {"-xvf", sshPath, "-C", mountPoint})) {
        emit errorOccurred("Failed to extract SSH");
        return -1;
    }
    
    // Extract RamdiskBins
    QString binsPath = QCoreApplication::applicationDirPath() + "/resources/RamdiskBins.tar";
    emit patchingProgress("Ramdisk", 40);
    if (!runCommand("/usr/bin/tar", {"-xvf", binsPath, "-C", mountPoint})) {
        emit errorOccurred("Failed to extract RamdiskBins");
        return -1;
    }
    
    if (!ssh) {
        // Add Cydia
        emit patchingProgress("Ramdisk", 50);
        QString cydiaPath = QCoreApplication::applicationDirPath() + "/resources/ATV-Cydia.tgz";
        QDir().mkpath(mountPoint + "files/cydia/");
        if (!runCommand("/usr/bin/tar", {"-xpzf", cydiaPath, "-C", mountPoint + "files/cydia/"})) {
            emit errorOccurred("Failed to extract Cydia");
            return -1;
        }
        
        // Add compatibility debs
        QString debsPath = QCoreApplication::applicationDirPath() + "/resources/Debs.tar";
        if (!runCommand("/usr/bin/tar", {"-xvf", debsPath, "-C", mountPoint + "files/"})) {
            emit errorOccurred("Failed to extract debs");
            return -1;
        }
        
        // Add p0sixspwn untether
        QString p0sixPath = QCoreApplication::applicationDirPath() + "/resources/p0sixspwn.tgz";
        QDir().mkpath(mountPoint + "files/p0sixspwn/");
        if (!runCommand("/usr/bin/tar", {"-xpzf", p0sixPath, "-C", mountPoint + "files/p0sixspwn/"})) {
            emit errorOccurred("Failed to extract p0sixspwn");
            return -1;
        }
        
        // Add etasonATV untether
        QString etasonPath = QCoreApplication::applicationDirPath() + "/resources/tihmstar-untether.tar";
        QDir().mkpath(mountPoint + "files/etasonATV/");
        if (!runCommand("/usr/bin/tar", {"-xpvf", etasonPath, "-C", mountPoint + "files/etasonATV/"})) {
            emit errorOccurred("Failed to extract etasonATV untether");
            return -1;
        }
        
        // Move files from bundle
        emit patchingProgress("Ramdisk", 70);
        moveFileFromBundle("rtbuddyd", "bin");
        moveFileFromBundle("kodi", "png");
        moveFileFromBundle("nito", "png");
        moveFileFromBundle("joshtv", "list");
        moveFileFromBundle("pubkey", "key");
        moveFileFromBundle("xbmc", "list");
        moveFileFromBundle("", "blackb0x");
        moveFileFromBundle("com.blackb0x.postinstall", "plist");
        moveFileFromBundle("com.openssh.sshd", "plist");
        moveFileFromBundle("setup", "sh");
        moveFileFromBundle("profile", "");
        moveFileFromBundle("fstab", "atv");
    }
    
    // Copy ssh.tar to ramdisk for post-install
    QFile::copy(sshPath, mountPoint + "ssh.tar");
    
    // Detach
    emit patchingProgress("Ramdisk", 85);
    if (!runCommand("/usr/bin/hdiutil", {"detach", mountPoint})) {
        emit errorOccurred("Failed to detach ramdisk");
        return -1;
    }
    
    // Re-encrypt
    emit patchingProgress("Ramdisk", 90);
    char* decrypted_c2 = strdup(decryptedDMG.toUtf8().constData());
    char* patched_c2 = strdup(patchedDMG.toUtf8().constData());
    char* key_c2 = strdup(key("RestoreRamdisk").toUtf8().constData());
    char* iv_c2 = strdup(iv("RestoreRamdisk").toUtf8().constData());
    char* path_c = strdup(path.toUtf8().constData());
    
    ret = decrypt(decrypted_c2, patched_c2, key_c2, iv_c2, "FALSE", path_c);
    free(decrypted_c2); free(patched_c2); free(key_c2); free(iv_c2); free(path_c);
    if (ret != 0) {
        emit errorOccurred("Failed to re-encrypt ramdisk");
        return -1;
    }
    
    // Cleanup
    QFile::remove(decryptedDMG);
    
    m_outputPaths[4] = patchedDMG;
    m_ramdiskReady = true;
    emit patchingFinished("Ramdisk", true, patchedDMG);
    emit patchingProgress("Ramdisk", 100);
    checkPatchingComplete();
    
    return 1;
}

QString Patcher::getRealVersion(const QString& version) {
    QStringList parts = version.split('.');
    int major = parts.value(0).toInt();
    int minor = parts.value(1).toInt();
    int patch = parts.value(2).toInt();
    
    if (major == 4) {
        return (minor < 4) ? "4.0" : "5.0";
    } else if (major == 5) {
        return (minor == 0) ? "5.0" : "6.0";
    } else if (major == 6) {
        return "7.0";
    } else if (major == 7) {
        return (minor == 0 && patch == 0) ? "8.0" : "8.1";
    }
    return "8.1";
}

QString Patcher::versionString(const QString& path) {
    QFileInfo info(path);
    QString firmwareStr = info.dir().dirName();  // e.g., "AppleTV3,2_8.4.1_12H523"
    QStringList parts = firmwareStr.split('_');
    if (parts.size() >= 2) {
        return parts[1];
    }
    return "8.4.1";
}

QString Patcher::decryptedPath(const QString& path) {
    return QFileInfo(path).absolutePath() + "/" + QFileInfo(path).baseName() + ".dec";
}

QString Patcher::patchedPath(const QString& path) {
    return QFileInfo(path).absolutePath() + "/" + QFileInfo(path).baseName() + ".patched";
}

QString Patcher::outputPath(const QString& path) {
    return QFileInfo(path).absolutePath() + "/" + QFileInfo(path).baseName();
}

QString Patcher::patchedDMGPath(const QString& path) {
    return QFileInfo(path).absolutePath() + "/" + QFileInfo(path).baseName() + "-patched.dmg";
}

QString Patcher::decryptedDMGPath(const QString& path) {
    return QFileInfo(path).absolutePath() + "/" + QFileInfo(path).baseName() + "-decrypted.dmg";
}

QString Patcher::downgradePath(const QString& path) {
    return QFileInfo(path).absolutePath() + "/" + QFileInfo(path).baseName() + ".downgrade";
}

QString Patcher::prebootPath(const QString& path) {
    return QFileInfo(path).absolutePath() + "/" + QFileInfo(path).baseName() + ".preboot";
}

QString Patcher::iv(const QString& imageName) {
    if (m_keys.contains(imageName) && m_keys[imageName].size() > 0) {
        return m_keys[imageName][0];
    }
    return QString();
}

QString Patcher::key(const QString& imageName) {
    if (m_keys.contains(imageName) && m_keys[imageName].size() > 1) {
        return m_keys[imageName][1];
    }
    return QString();
}

void Patcher::moveFileFromBundle(const QString& fileName, const QString& fileType) {
    QString srcPath;
    if (fileType.isEmpty()) {
        srcPath = QCoreApplication::applicationDirPath() + "/resources/" + fileName;
    } else {
        srcPath = QCoreApplication::applicationDirPath() + "/resources/" + fileName + "." + fileType;
    }
    
    QString destPath = "/tmp/blackb0x_ramdisk/files/";
    if (fileType.isEmpty()) {
        destPath += fileName;
    } else {
        destPath += fileName + "." + fileType;
    }
    
    QFile::copy(srcPath, destPath);
}

int Patcher::runCommand(const QString& cmd, const QStringList& args) {
    QProcess process;
    process.start(cmd, args);
    if (!process.waitForFinished(300000)) {  // 5 minute timeout
        qDebug() << "Command timed out:" << cmd << args;
        return 0;
    }
    
    int ret = process.exitCode();
    qDebug() << "Command:" << cmd << args << "exit code:" << ret;
    if (ret != 0) {
        qDebug() << "stderr:" << process.readAllStandardError();
    }
    return ret == 0;
}

void Patcher::checkPatchingComplete() {
    bool ready = m_iBSSReady && m_kernelReady && m_deviceTreeReady;
    
    if (!m_onlyBootComponents) {
        ready = ready && m_iBECReady && m_ramdiskReady;
    } else {
        // For tethered boot, we need the boot iBEC (index 2)
        ready = ready && !m_outputPaths[2].isEmpty();
    }
    
    if (ready) {
        emit allComponentsReady(m_outputPaths);
    }
}
