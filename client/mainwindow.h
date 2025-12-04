// mainwindow.h
#pragma once
#include <QLabel>
#include <QMainWindow>
#include <QProgressBar>
#include <QListWidget>
#include <QPushButton>
#include <QImage>
#include <QMap>
#include <QFileInfo>
#include "ocr_client.h"

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onUploadClicked();
    void onResultReceived(const QString &imageId, const QString &filename, 
                         const QString &text, bool success, float confidence);
    void updateProgress(int current, int total);
    void onServerConnected(bool connected);
    void onError(const QString &message);

private:
    void setupUI();
    void processImage(const QString &filePath);

    OCRClient *m_ocrClient;
    QProgressBar *m_progressBar;
    QListWidget *m_resultList;
    QPushButton *m_uploadButton;
    QLineEdit *m_serverAddress;
    QPushButton *m_connectButton;

    QMap<QString, QListWidgetItem*> m_resultItems;
    QLabel *m_statusLabel;
    int m_totalImages;
    int m_processedImages;
};