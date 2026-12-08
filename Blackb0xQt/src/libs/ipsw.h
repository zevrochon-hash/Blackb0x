#pragma once

#include <QtCore/QObject>
#include <QtCore/QString>
#include <QtCore/QMap>
#include <QtCore/QUrl>
#include <QtNetwork/QNetworkAccessManager>
#include <QtNetwork/QNetworkReply>
#include <functional>
#include <memory>

class IPSWDownloader;

class IPSWFetch : public QObject {
    Q_OBJECT
    
public:
    explicit IPSWFetch(QObject* parent = nullptr);
    ~IPSWFetch();
    
    // Load IPSW URL for fragmentzip
    void loadIPSW(const QString& url);
    
    // Download a specific component from the IPSW
    void downloadComponent(const QString& componentName, 
                          std::function<void(const QString& filePath, int slot)> callback);
    
    // Get firmware URL for device/build
    void firmwareForDevice(const QString& deviceModel, const QString& buildID,
                          std::function<void(const QString& firmwareURL)> callback);
    
    // Get latest firmware for device
    void latestFirmwareForDevice(const QString& deviceModel,
                                std::function<void(const QString& firmwareURL)> callback);
    
    // Get keys for device/build (from bundled resources)
    QMap<QString, QStringList> keysForDevice(const QString& device, const QString& buildID);
    
signals:
    void downloadProgress(int slot, int progress);
    void downloadFinished(int slot, const QString& filePath);
    void error(const QString& message);
    
private:
    QString m_baseURL = "https://api.ipsw.me/v2.1/";
    QString m_currentIPSWURL;
    std::unique_ptr<IPSWDownloader> m_downloader;
    QNetworkAccessManager* m_networkManager;
    
    void fetchJSON(const QString& url, std::function<void(const QJsonDocument&)> callback);
};
