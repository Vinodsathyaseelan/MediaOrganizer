#ifndef FILESCANNER_H
#define FILESCANNER_H

#include <QObject>
#include <QString>
#include <QStringList>
#include <QDir>
#include <vector>
#include <memory>
#include "FileItem.h"

class FileScanner : public QObject {
    Q_OBJECT

public:
    explicit FileScanner(QObject* parent = nullptr);
    
    void scanDirectory(const QString& path);
    void stop();
    
    const std::vector<std::shared_ptr<FileItem>>& getFiles() const { return m_files; }
    
    // Supported file extensions
    static QStringList getMediaExtensions();
    static QStringList getDocumentExtensions();
    
signals:
    void scanStarted();
    void fileFound(const QString& path);
    void scanProgress(int filesFound);
    void scanCompleted(int totalFiles);
    void scanError(const QString& error);
    
private:
    void scanRecursive(const QDir& dir);
    bool isTargetFile(const QString& fileName);
    
    std::vector<std::shared_ptr<FileItem>> m_files;
    bool m_stopRequested;
    int m_fileCount;
};

#endif // FILESCANNER_H
