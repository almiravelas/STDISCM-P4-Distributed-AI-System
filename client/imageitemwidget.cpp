#include "imageitemwidget.h"
#include <QFileInfo>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QGroupBox>
#include <QTextEdit>
#include <QFont>

ImageItemWidget::ImageItemWidget(QWidget *parent)
    : QWidget(parent)
    , m_imageLabel(new QLabel(this))
    , m_textEdit(new QTextEdit(this))
{
    // Main layout will be horizontal: Image | Text
    QHBoxLayout *mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(10);

    // Left side - Image
    m_imageLabel->setMinimumSize(150, 150);
    m_imageLabel->setAlignment(Qt::AlignCenter);
    m_imageLabel->setStyleSheet(R"(
        QLabel {
            background-color: #f8f9fa;
            border: 1px solid #e0e0e0;
            border-radius: 2px;
            padding: 2px;
        }
    )");
    m_imageLabel->setScaledContents(true);
    m_imageLabel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    
    // Right side - Text
    m_textEdit->setReadOnly(true);
    m_textEdit->setFont(QFont("Segoe UI", 8));
    m_textEdit->setStyleSheet(R"(
        QTextEdit {
            background-color: #ffffff;
            border: 1px solid #e0e0e0;
            border-radius: 2px;
            padding: 4px;
            margin: 0;
            min-width: 100px;
            min-height: 50px;
            max-height: 150px;
        }
    )");
    m_textEdit->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_textEdit->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_textEdit->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);
    
    // Add widgets to main layout
    mainLayout->addWidget(m_imageLabel, 1);  // Image takes more space
    mainLayout->addWidget(m_textEdit, 1);    // Text takes less space
}

void ImageItemWidget::setData(const QPixmap &image, const QString &/*filename*/, const QString &text) {
    // Set image
    if (!image.isNull()) {
        QPixmap scaled = image.scaled(
            150, 150, 
            Qt::KeepAspectRatio, 
            Qt::SmoothTransformation
        );
        m_imageLabel->setPixmap(scaled);
    } else {
        m_imageLabel->setText("No image");
    }

    // Set text
    m_textEdit->setPlainText(text.isEmpty() ? "No text detected" : text);
    m_textEdit->setFixedHeight(m_textEdit->document()->size().height() + 10);
}