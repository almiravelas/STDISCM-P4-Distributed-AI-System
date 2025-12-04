// main.cpp
#include "mainwindow.h"
#include <QApplication>
#include <QStyleFactory>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    
    // Set application style
    QApplication::setStyle(QStyleFactory::create("Fusion"));
    
    // Set application info
    QCoreApplication::setApplicationName("Distributed OCR System");
    QCoreApplication::setApplicationVersion("1.0.0");
    QCoreApplication::setOrganizationName("YourOrganization");
    
    // Create and show main window
    MainWindow w;
    w.show();
    
    return a.exec();
}