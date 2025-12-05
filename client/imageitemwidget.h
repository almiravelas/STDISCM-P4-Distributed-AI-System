#pragma once

#include <QWidget>
#include <QLabel>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QScrollArea>
#include <QGroupBox>
#include <QTextEdit>
#include <QFileInfo>

class ImageItemWidget : public QWidget {
    Q_OBJECT
public:
    explicit ImageItemWidget(QWidget *parent = nullptr);
    void setData(const QPixmap &image, const QString &filename, const QString &text);

private:
    QLabel *m_imageLabel;
    QTextEdit *m_textEdit;
    // Removed m_filenameLabel as requested
};