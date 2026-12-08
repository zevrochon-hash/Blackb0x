#include "mainwindow.h"
#include <QtWidgets/QApplication>
#include <QtCore/QDir>
#include <QtCore/QStandardPaths>
#include <QtCore/QDebug>
#include <QtCore/QLocale>
#include <QtCore/QTranslator>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    
    app.setApplicationName("Blackb0x");
    app.setApplicationDisplayName("Blackb0x - Apple TV 2/3 Jailbreak");
    app.setApplicationVersion("1.0.0");
    app.setOrganizationName("NSSpiral");
    app.setOrganizationDomain("nsspiral.com");
    
    // Set application style
    app.setStyle("Fusion");
    
    // Create documents directory for Blackb0x
    QString docsPath = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    QString blackb0xPath = QDir(docsPath).filePath("Blackb0x");
    QDir().mkpath(blackb0xPath);
    
    // Load translator if available
    QTranslator translator;
    QString locale = QLocale::system().name();
    if (translator.load(QString(":/translations/blackb0x_%1").arg(locale))) {
        app.installTranslator(&translator);
    }
    
    // Create and show main window
    MainWindow window;
    window.show();
    
    return app.exec();
}
