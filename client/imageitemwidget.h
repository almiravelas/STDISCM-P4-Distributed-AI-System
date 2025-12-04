// imageitemwidget.h
#pragma once

#include <QWidget>
#include <QLabel>
#include <QProgressBar>
#include <QHBoxLayout>
#include <QVBoxLayout>

class ImageItemWidget : public QWidget {
    Q_OBJECT
public:
    explicit ImageItemWidget(QWidget* parent = nullptr);
    void setImage(const QImage& image);
    void setFilename(const QString& filename);
    void setProgress(int value);
    void setResult(const QString& text);
    void setError(const QString& error);

private:
    QLabel* m_thumbnailLabel;
    QLabel* m_filenameLabel;
    QLabel* m_resultLabel;
    QProgressBar* m_progressBar;
};