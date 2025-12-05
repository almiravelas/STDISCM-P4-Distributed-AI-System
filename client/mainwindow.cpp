// mainwindow.cpp
#include "mainwindow.h"
#include <QFileDialog>
#include <QMessageBox>
#include <QUuid>
#include <QImageReader>
#include <QDebug>
#include <QFileInfo>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QListWidget>
#include <QProgressBar>

MainWindow::MainWindow(QWidget *parent)
     : QMainWindow(parent)
    , m_ocrClient(nullptr)
    , m_totalImages(0)
    , m_processedImages(0)
    , m_progressBar(new QProgressBar(this))
    , m_resultList(new QListWidget(this))
    , m_uploadButton(new QPushButton("Upload Images", this))
    , m_serverAddress(new QLineEdit(this))
    , m_connectButton(new QPushButton("Connect", this))
    , m_statusLabel(new QLabel(this)) 
{
    // Set window properties
    setWindowTitle("Distributed OCR Client");
    resize(800, 600);

    // Create main widget and layout
    QWidget *centralWidget = new QWidget(this);
    QVBoxLayout *mainLayout = new QVBoxLayout(centralWidget);

    // Server connection section
    QHBoxLayout *serverLayout = new QHBoxLayout();
    m_serverAddress->setPlaceholderText("Enter server address (e.g., localhost:50051)");
    serverLayout->addWidget(new QLabel("Server:"));
    serverLayout->addWidget(m_serverAddress);
    serverLayout->addWidget(m_connectButton);

    // Progress bar
    m_progressBar->setRange(0, 100);
    m_progressBar->setValue(0);
    m_progressBar->setTextVisible(true);

    // Status label
    m_statusLabel->setAlignment(Qt::AlignCenter);
    m_statusLabel->setStyleSheet("QLabel { color: red; font-weight: bold; }");

    // Result list
    m_resultList->setAlternatingRowColors(true);
    m_resultList->setViewMode(QListView::ListMode);
    m_resultList->setResizeMode(QListView::Adjust);
    m_resultList->setUniformItemSizes(false);
    m_resultList->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_resultList->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_resultList->setSelectionMode(QAbstractItemView::NoSelection);
    m_resultList->setSpacing(10); 

    // Add widgets to main layout
    mainLayout->addLayout(serverLayout);
    mainLayout->addWidget(m_statusLabel);
    mainLayout->addWidget(new QLabel("Progress:"));
    mainLayout->addWidget(m_progressBar);
    mainLayout->addWidget(new QLabel("Results:"));
    mainLayout->addWidget(m_resultList);
    mainLayout->addWidget(m_uploadButton);

    // Set central widget
    setCentralWidget(centralWidget);

    // Initialize client
    m_ocrClient = new OCRClient("", this);
    
    // Connect signals
    connect(m_ocrClient, &OCRClient::resultReady, 
            this, &MainWindow::onResultReceived);
    connect(m_ocrClient, &OCRClient::progressUpdated,
            this, &MainWindow::updateProgress);
    connect(m_ocrClient, &OCRClient::connectionStatusChanged,
            this, &MainWindow::onServerConnected);
    connect(m_ocrClient, &OCRClient::errorOccurred,
            this, &MainWindow::onError);
    
    // Connect UI buttons
    connect(m_connectButton, &QPushButton::clicked, [this]() {
        QString address = m_serverAddress->text().trimmed();
        if (address.isEmpty()) {
            QMessageBox::warning(this, "Error", "Please enter a server address");
            return;
        }
        m_ocrClient->connectToServer(address.toStdString());
    });
    
    connect(m_uploadButton, &QPushButton::clicked, this, &MainWindow::onUploadClicked);
    
    // Set window title
    setWindowTitle("Distributed OCR System");
}

MainWindow::~MainWindow()
{
    // All QObjects are children of MainWindow and will be deleted automatically
}

void MainWindow::onUploadClicked()
{
    QStringList fileNames = QFileDialog::getOpenFileNames(
        this, "Select Images", "",
        "Images (*.png *.jpg *.jpeg *.bmp)");
    
    if (fileNames.isEmpty()) return;

    // If previous batch is complete, start a new one
    if (m_processedImages == m_totalImages && m_processedImages > 0) {
        m_resultList->clear();
        m_resultItems.clear();
        m_totalImages = 0;
        m_processedImages = 0;
        m_progressBar->setValue(0);
    }

    m_totalImages += fileNames.size();
    m_progressBar->setMaximum(m_totalImages);
    
    foreach (const QString &fileName, fileNames) {
        processImage(fileName);
    }
}

void MainWindow::processImage(const QString &filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, "Error", "Could not open file: " + filePath);
        return;
    }
    
    QByteArray imageData = file.readAll();
    file.close();
    
    // Get filename
    QFileInfo fileInfo(filePath);
    QString filename = fileInfo.fileName();
    
    // Generate unique ID for this image
    QString imageId = QUuid::createUuid().toString();
    
    // Store image data in cache for later display
    m_imageCache[imageId] = imageData;  // ADD THIS LINE
    
    // Create list item for this image
    QListWidgetItem *item = new QListWidgetItem(filename);
    item->setData(Qt::UserRole, imageId);
    m_resultList->addItem(item);
    m_resultItems[imageId] = item;
    
    
    // Send to OCR client
    std::vector<unsigned char> imageDataVec(imageData.begin(), imageData.end());
    m_ocrClient->processImage(
        imageId.toStdString(),
        imageDataVec,
        filename.toStdString(),
        [this](const ocr::OCRResponse& response, bool success) {
            // This will be handled by the resultReady signal
        }
    );
}

void MainWindow::onResultReceived(const QString &imageId, const QString &text, 
                                 bool /*success*/, float /*confidence*/,
                                 const QByteArray &/*processedImageData*/) {
    // Find or create the list item
    QListWidgetItem *item = m_resultItems.value(imageId, nullptr);
    if (!item) {
        item = new QListWidgetItem();
        item->setFlags(item->flags() & ~Qt::ItemIsSelectable);
        m_resultList->addItem(item);
        m_resultItems.insert(imageId, item);
    }

    // Create or get the custom widget
    ImageItemWidget *widget = qobject_cast<ImageItemWidget*>(m_resultList->itemWidget(item));
    if (!widget) {
        widget = new ImageItemWidget();
        item->setSizeHint(widget->sizeHint());
        m_resultList->setItemWidget(item, widget);
    }

    // Load the original image
    QPixmap originalPixmap;
    if (m_imageCache.contains(imageId)) {
        originalPixmap.loadFromData(m_imageCache[imageId]);
    }

    // Update the widget with the image and text
    widget->setData(originalPixmap, imageId, text);

    // Update progress
    m_processedImages++;
    updateProgress(m_processedImages, m_totalImages);
}

void MainWindow::updateProgress(int current, int total)
{
    m_progressBar->setValue(current);
    m_progressBar->setMaximum(total > 0 ? total : 1);
    m_progressBar->setFormat(QString("%1/%2 images processed").arg(current).arg(total));
}

void MainWindow::onServerConnected(bool connected)
{
    m_connectButton->setEnabled(!connected);
    m_serverAddress->setEnabled(!connected);
    m_uploadButton->setEnabled(connected);
    
    if (connected) {
        m_statusLabel->setText("Connected to server");
        m_statusLabel->setStyleSheet("QLabel { color: green; font-weight: bold; }");
    } else {
        m_statusLabel->setText("Disconnected from server");
        m_statusLabel->setStyleSheet("QLabel { color: red; font-weight: bold; }");
    }
}

void MainWindow::onError(const QString &message)
{
    QMessageBox::critical(this, "Error", message);
}