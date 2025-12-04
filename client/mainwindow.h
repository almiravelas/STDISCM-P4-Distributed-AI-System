// mainwindow.h
#pragma once
#include <QLabel>
#include <QMainWindow>
#include <QProgressBar>
#include <QListWidget>
#include <QPushButton>
#include <QLineEdit>
#include <QImage>
#include <QMap>
#include <QFileInfo>
#include <QByteArray>
#include "ocr_client.h"
#include "imageitemwidget.h"

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onUploadClicked();
    void onResultReceived(const QString &imageId, const QString &text, 
                     bool success, float confidence,
                     const QByteArray &processedImageData = QByteArray());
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
    QMap<QString, QByteArray> m_imageCache;  // ADD THIS LINE
    QLabel *m_statusLabel;
    int m_totalImages;
    int m_processedImages;
};