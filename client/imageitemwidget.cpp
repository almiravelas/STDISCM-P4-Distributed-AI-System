#include "imageitemwidget.h"
#include <QFileInfo>
#include <QScrollArea>
#include <QGroupBox>
#include <QTextEdit>
#include <QFont>

ImageItemWidget::ImageItemWidget(QWidget *parent)
    : QWidget(parent)
    , m_originalLabel(new QLabel(this))
    , m_processedLabel(new QLabel(this))
    , m_textLabel(new QLabel(this))
    , m_filenameLabel(new QLabel(this))
    , m_textEdit(new QTextEdit(this))
{
    // Main layout
    QHBoxLayout *mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(15);
    setLayout(mainLayout);

    // Left side - Original and Processed images
    QVBoxLayout *imagesLayout = new QVBoxLayout();
    imagesLayout->setSpacing(10);

    // Original image with scroll area
    QGroupBox *originalGroup = new QGroupBox("Original Image", this);
    QVBoxLayout *originalLayout = new QVBoxLayout(originalGroup);
    QScrollArea *originalScroll = new QScrollArea(this);
    originalScroll->setWidgetResizable(true);
    originalScroll->setWidget(m_originalLabel);
    originalScroll->setMinimumSize(300, 200);
    originalLayout->addWidget(originalScroll);
    originalGroup->setLayout(originalLayout);

    // Processed image with scroll area
    QGroupBox *processedGroup = new QGroupBox("Processed Image", this);
    QVBoxLayout *processedLayout = new QVBoxLayout(processedGroup);
    QScrollArea *processedScroll = new QScrollArea(this);
    processedScroll->setWidgetResizable(true);
    processedScroll->setWidget(m_processedLabel);
    processedScroll->setMinimumSize(300, 200);
    processedLayout->addWidget(processedScroll);
    processedGroup->setLayout(processedLayout);

    // Add image groups to the left side
    imagesLayout->addWidget(originalGroup);
    imagesLayout->addWidget(processedGroup);

    // Right side - Extracted text
    QGroupBox *textGroup = new QGroupBox("Extracted Text", this);
    QVBoxLayout *textLayout = new QVBoxLayout(textGroup);
    
    // Filename
    m_filenameLabel->setStyleSheet("font-weight: bold; color: #2c3e50;");
    textLayout->addWidget(m_filenameLabel);
    
    // Text area
    m_textEdit->setReadOnly(true);
    m_textEdit->setTextColor(Qt::black);
    m_textEdit->setFont(QFont("Arial", 10));
    m_textEdit->setStyleSheet("background-color: #f8f9fa; border: 1px solid #ddd; border-radius: 4px;");
    textLayout->addWidget(m_textEdit);
    
    textGroup->setLayout(textLayout);

    // Add all to main layout
    mainLayout->addLayout(imagesLayout, 2);  // 2/3 of the width
    mainLayout->addWidget(textGroup, 1);     // 1/3 of the width

    // Styling
    setStyleSheet(
        "QGroupBox { border: 1px solid #ddd; border-radius: 4px; margin-top: 10px; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 10px; padding: 0 3px; }"
    );
}

void ImageItemWidget::setData(const QPixmap &original, const QPixmap &processed, 
                             const QString &filename, const QString &text) {
    // Set filename
    QFileInfo fileInfo(filename);
    m_filenameLabel->setText(QString("File: %1").arg(fileInfo.fileName()));
    
    // Set original image with better scaling and aspect ratio
    if (!original.isNull()) {
        QPixmap scaled = original.scaledToWidth(400, Qt::SmoothTransformation);
        m_originalLabel->setPixmap(scaled);
        m_originalLabel->adjustSize();
    } else {
        m_originalLabel->setText("No original image available");
        m_originalLabel->setAlignment(Qt::AlignCenter);
    }
    
    // Set processed image with better scaling and aspect ratio
    if (!processed.isNull()) {
        QPixmap scaled = processed.scaledToWidth(400, Qt::SmoothTransformation);
        m_processedLabel->setPixmap(scaled);
        m_processedLabel->adjustSize();
    } else {
        m_processedLabel->setText("No processed image available");
        m_processedLabel->setAlignment(Qt::AlignCenter);
    }
    
    // Set extracted text
    m_textEdit->setText(text.isEmpty() ? "No text detected" : text);
    
    // Update layout
    adjustSize();
    updateGeometry();
}