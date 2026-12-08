#include "ipsw.h"
#include "ipsw_downloader.h"
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QJsonArray>
#include <QtCore/QStandardPaths>
#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QDebug>

IPSWFetch::IPSWFetch(QObject* parent) : QObject(parent) {
    m_networkManager = new QNetworkAccessManager(this);
    m_downloader = std::make_unique<IPSWDownloader>();
}

IPSWFetch::~IPSWFetch() = default;

void IPSWFetch::loadIPSW(const QString& url) {
    m_currentIPSWURL = url;
    m_downloader->loadIPSW(url);
}

void IPSWFetch::downloadComponent(const QString& componentName, 
                                  std::function<void(const QString& filePath, int slot)> callback) {
    // Determine download slot
    int slot = m_downloader->getDownloadSlot(componentName);
    
    // Set up progress callback for this slot
    m_downloader->setProgressCallback(slot, [this, slot](int progress) {
        emit downloadProgress(slot, progress);
    });
    
    // Download in background thread
    QThread* thread = QThread::create([this, componentName, slot, callback]() {
        QString filePath = m_downloader->downloadComponent(componentName);
        if (!filePath.isEmpty()) {
            QMetaObject::invokeMethod(this, [this, slot, filePath, callback]() {
                callback(filePath, slot);
                emit downloadFinished(slot, filePath);
            });
        } else {
            QMetaObject::invokeMethod(this, [this, slot]() {
                emit error(QString("Failed to download %1").arg(componentName));
            });
        }
    });
    thread->start();
}

void IPSWFetch::firmwareForDevice(const QString& deviceModel, const QString& buildID,
                                  std::function<void(const QString& firmwareURL)> callback) {
    QString url;
    if (buildID.isEmpty()) {
        url = QString("%1%2/latest/url").arg(m_baseURL, deviceModel);
    } else {
        url = QString("%1%2/%3/url").arg(m_baseURL, deviceModel, buildID);
    }
    
    fetchJSON(url, [callback](const QJsonDocument& doc) {
        QString firmwareURL = doc.toJson(QJsonDocument::Compact);
        // The API returns a JSON string, need to parse it
        QJsonDocument urlDoc = QJsonDocument::fromJson(firmwareURL.toUtf8());
        if (urlDoc.isString()) {
            callback(urlDoc.toString());
        } else {
            callback(QString());
        }
    });
}

void IPSWFetch::latestFirmwareForDevice(const QString& deviceModel,
                                        std::function<void(const QString& firmwareURL)> callback) {
    firmwareForDevice(deviceModel, QString(), callback);
}

QMap<QString, QStringList> IPSWFetch::keysForDevice(const QString& device, const QString& buildID) {
    // Load keys from bundled resource file
    QString resourceName = QString(":/keys/%1_%2.keys").arg(device, buildID);
    QFile file(resourceName);
    
    QMap<QString, QStringList> keys;
    
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream in(&file);
        while (!in.atEnd()) {
            QString line = in.readLine().trimmed();
            if (line.isEmpty() || line.startsWith('#')) continue;
            
            // Format: imageName:iv:key
            QStringList parts = line.split(':');
            if (parts.size() >= 3) {
                keys[parts[0]] = {parts[1], parts[2]};
            }
        }
        file.close();
    }
    
    return keys;
}

void IPSWFetch::fetchJSON(const QString& url, std::function<void(const QJsonDocument&)> callback) {
    QNetworkRequest request(QUrl(url));
    QNetworkReply* reply = m_networkManager->get(request);
    
    connect(reply, &QNetworkReply::finished, this, [reply, callback]() {
        if (reply->error() == QNetworkReply::NoError) {
            QByteArray data = reply->readAll();
            QJsonDocument doc = QJsonDocument::fromJson(data);
            callback(doc);
        } else {
            qDebug() << "Network error:" << reply->errorString();
            callback(QJsonDocument());
        }
        reply->deleteLater();
    });
}
