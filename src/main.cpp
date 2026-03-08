#include <QApplication>
#include "MainWindow.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    
    app.setApplicationName("MediaOrganizer");
    app.setApplicationVersion("1.0.0");
    app.setOrganizationName("MediaOrganizer");
    
    MainWindow window;
    window.setWindowTitle("Media Organizer - Duplicate File Detector");
    window.resize(1200, 800);
    window.show();
    
    return app.exec();
}
