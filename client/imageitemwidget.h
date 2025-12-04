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
    void setData(const QPixmap &original, const QPixmap &processed, 
                const QString &filename, const QString &text);

private:
    QLabel *m_originalLabel;
    QLabel *m_processedLabel;
    QLabel *m_textLabel;
    QLabel *m_filenameLabel;
    QTextEdit *m_textEdit;  // Added for text display
};