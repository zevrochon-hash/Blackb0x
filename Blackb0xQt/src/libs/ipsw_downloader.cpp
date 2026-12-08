#include "ipsw_downloader.h"
#include "libfragmentzip/libfragmentzip.h"
#include <QtCore/QDir>
#include <QtCore/QFileInfo>
#include <QtCore/QStandardPaths>
#include <QtCore/QDebug>
#include <QtCore/QThread>

IPSWDownloader::DownloadWrapper* IPSWDownloader::s_currentWrapper = nullptr;

IPSWDownloader::IPSWDownloader(QObject* parent) : QObject(parent) {
    // Initialize 5 download slots
    for (int i = 1; i <= 5; ++i) {
        auto wrapper = std::make_unique<DownloadWrapper>();
        wrapper->downloaderNo = i;
        m_downloaders[i] = std::move(wrapper);
    }
}

IPSWDownloader::~IPSWDownloader() = default;

bool IPSWDownloader::loadIPSW(const QString& url) {
    QMutexLocker locker(&m_mutex);
    
    m_ipswURL = url;
    
    // Create download folder
    QString documentsPath = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    m_ipswFolder = QDir(documentsPath).filePath("Blackb0x/" + QFileInfo(url).baseName());
    QDir().mkpath(m_ipswFolder);
    
    // Open IPSW with fragmentzip for each downloader
    char* urlCStr = strdup(url.toUtf8().constData());
    
    for (auto& pair : m_downloaders) {
        DownloadWrapper* wrapper = pair.second.get();
        wrapper->ipsw = fragmentzip_open(urlCStr);
        if (!wrapper->ipsw) {
            qDebug() << "Failed to open IPSW for downloader" << wrapper->downloaderNo;
            free(urlCStr);
            return false;
        }
    }
    
    free(urlCStr);
    return true;
}

QString IPSWDownloader::downloadComponent(const QString& componentPath) {
    // Find available downloader slot
    DownloadWrapper* wrapper = nullptr;
    {
        QMutexLocker locker(&m_mutex);
        for (auto& pair : m_downloaders) {
            if (pair.second->componentURL.isEmpty() || pair.second->componentURL == componentPath) {
                wrapper = pair.second.get();
                break;
            }
        }
        
        if (!wrapper) {
            // Use next available
            wrapper = m_downloaders[m_nextSlot].get();
            m_nextSlot = (m_nextSlot % 5) + 1;
        }
        
        wrapper->componentURL = componentPath;
    }
    
    // Prepare output path
    QString outPath = QDir(m_ipswFolder).filePath(componentPath);
    QDir().mkpath(QFileInfo(outPath).absolutePath());
    
    // Set current wrapper for static callback
    s_currentWrapper = wrapper;
    
    // Download component
    char* componentCStr = strdup(componentPath.toUtf8().constData());
    char* outPathCStr = strdup(outPath.toUtf8().constData());
    
    int result = fragmentzip_download_file(wrapper->ipsw, componentCStr, outPathCStr, 
                                           [](unsigned int progress) {
                                               if (s_currentWrapper && s_currentWrapper->progressCallback) {
                                                   s_currentWrapper->progressCallback(static_cast<int>(progress));
                                               }
                                           });
    
    free(componentCStr);
    free(outPathCStr);
    s_currentWrapper = nullptr;
    
    if (result != 0) {
        qDebug() << "Failed to download component:" << componentPath << "error:" << result;
        return QString();
    }
    
    return outPath;
}

int IPSWDownloader::getDownloadSlot(const QString& componentName) {
    QMutexLocker locker(&m_mutex);
    
    for (auto& pair : m_downloaders) {
        if (pair.second->componentURL == componentName) {
            return pair.first;
        }
    }
    
    // Return next available slot
    int slot = m_nextSlot;
    m_nextSlot = (m_nextSlot % 5) + 1;
    return slot;
}

void IPSWDownloader::setProgressCallback(int slot, std::function<void(int)> callback) {
    QMutexLocker locker(&m_mutex);
    auto it = m_downloaders.find(slot);
    if (it != m_downloaders.end()) {
        it->second->progressCallback = std::move(callback);
    }
}

void IPSWDownloader::progressCallbackStatic(unsigned int progress) {
    if (s_currentWrapper && s_currentWrapper->progressCallback) {
        s_currentWrapper->progressCallback(static_cast<int>(progress));
    }
}
