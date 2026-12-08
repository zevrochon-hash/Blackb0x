#pragma once

#include <QtCore/QObject>
#include <QtCore/QString>
#include <QtCore/QMap>
#include <QtCore/QThread>
#include <QtCore/QMutex>
#include <functional>
#include <memory>

// Forward declaration for fragmentzip
struct fragmentzip_t;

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
    void setProgressCallback(int slot, ProgressCallback callback);
    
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
        ProgressCallback progressCallback;
        
        ~DownloadWrapper() {
            if (ipsw) {
                fragmentzip_close(ipsw);
            }
        }
    };
    
    static void progressCallbackStatic(unsigned int progress, void* userData);
    
    QMap<int, std::unique_ptr<DownloadWrapper>> m_downloaders;
    QString m_ipswURL;
    QString m_ipswFolder;
    QMutex m_mutex;
    int m_nextSlot = 1;
};
