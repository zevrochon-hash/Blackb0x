#pragma once

#include <QtCore/QObject>
#include <QtCore/QString>
#include <QtCore/QMap>
#include <QtCore/QThread>
#include <QtCore/QMutex>
#include <functional>
#include <memory>

// Include libfragmentzip header for fragmentzip_t and fragmentzip_close
#include "libfragmentzip/libfragmentzip.h"

class IPSWDownloader : public QObject {
    Q_OBJECT
    
public:
    explicit IPSWDownloader(QObject* parent = nullptr);
    ~IPSWDownloader();
    
    // Load IPSW URL and prepare for fragment downloads
    bool loadIPSW(const QString& url);
    
    // Download a specific component
    QString downloadComponent(const QString& componentPath);
    
    // Get download slot for component (for progress tracking)
    int getDownloadSlot(const QString& componentName);
    
    // Set progress callback for a slot
    using ProgressCallback = std::function<void(int progress)>;
    void setProgressCallback(int slot, std::function<void(int)> callback);
    
    // Get the folder where IPSW components are extracted
    QString ipswFolder() const { return m_ipswFolder; }
    
signals:
    void downloadProgress(int slot, int progress);
    void downloadFinished(int slot, const QString& filePath);
    void error(const QString& message);
    
private:
    struct DownloadWrapper {
        fragmentzip_t* ipsw = nullptr;
        QString componentURL;
        int downloaderNo = 0;
        std::function<void(int)> progressCallback;
        
        ~DownloadWrapper() {
            if (ipsw) {
                fragmentzip_close(ipsw);
            }
        }
    };
    
    // Use std::map instead of QMap to support unique_ptr
    std::map<int, std::unique_ptr<DownloadWrapper>> m_downloaders;
    QString m_ipswURL;
    QString m_ipswFolder;
    QMutex m_mutex;
    int m_nextSlot = 1;
    
    // Current wrapper for static callback
    static DownloadWrapper* s_currentWrapper;
    
    static void progressCallbackStatic(unsigned int progress);
};
