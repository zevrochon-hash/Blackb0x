#pragma once

#include <QtWidgets/QDialog>
#include <QtWidgets/QLabel>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QProgressBar>
#include <QtWidgets/QVBoxLayout>
#include <QtGui/QPixmap>

class DFUHelper : public QDialog {
    Q_OBJECT
    
public:
    explicit DFUHelper(QWidget* parent = nullptr);
    ~DFUHelper() = default;
    
    void setInstructions(const QString& text);
    void setProgressVisible(bool visible);
    void setProgressValue(int value);
    
signals:
    void closed();
    void cancelled();
    
protected:
    void closeEvent(QCloseEvent* event) override;
    
private:
    void setupUI();
    
    QLabel* m_remoteImage;
    QLabel* m_instructionsLabel;
    QProgressBar* m_progressBar;
    QPushButton* m_cancelButton;
};
