#include "FileScanner.h"
#include <QDirIterator>
#include <QFileInfo>

FileScanner::FileScanner(QObject* parent)
    : QObject(parent), m_stopRequested(false), m_fileCount(0) {
}

QStringList FileScanner::getMediaExtensions() {
    return QStringList{
        "*.mp4", "*.avi", "*.mkv", "*.mov", "*.wmv", "*.flv", "*.webm", "*.m4v", "*.mpg", "*.mpeg",
        "*.mp3", "*.wav", "*.flac", "*.aac", "*.ogg", "*.wma", "*.m4a",
        "*.jpg", "*.jpeg", "*.png", "*.gif", "*.bmp", "*.tiff", "*.tif", "*.webp", "*.svg", "*.ico",
        "*.raw", "*.cr2", "*.nef", "*.arw", "*.dng"
    };
}

QStringList FileScanner::getDocumentExtensions() {
    return QStringList{
        "*.pdf", "*.doc", "*.docx", "*.txt", "*.rtf", "*.odt",
        "*.xls", "*.xlsx", "*.ods", "*.csv",
        "*.ppt", "*.pptx", "*.odp",
        "*.html", "*.htm", "*.xml", "*.json", "*.md"
    };
}

void FileScanner::scanDirectory(const QString& path) {
    m_files.clear();
    m_stopRequested = false;
    m_fileCount = 0;
    
    emit scanStarted();
    
    QDir dir(path);
    if (!dir.exists()) {
        emit scanError("Directory does not exist: " + path);
        return;
    }
    
    scanRecursive(dir);
    
    if (!m_stopRequested) {
        emit scanCompleted(m_fileCount);
    }
}

void FileScanner::scanRecursive(const QDir& dir) {
    if (m_stopRequested) {
        return;
    }
    
    // Get all supported extensions
    QStringList filters = getMediaExtensions() + getDocumentExtensions();
    
    QDirIterator it(dir.path(), filters, QDir::Files | QDir::NoSymLinks, 
                    QDirIterator::Subdirectories);
    
    while (it.hasNext() && !m_stopRequested) {
        QString filePath = it.next();
        
        if (isTargetFile(filePath)) {
            auto fileItem = std::make_shared<FileItem>(filePath);
            m_files.push_back(fileItem);
            m_fileCount++;
            
            emit fileFound(filePath);
            
            if (m_fileCount % 100 == 0) {
                emit scanProgress(m_fileCount);
            }
        }
    }
}

bool FileScanner::isTargetFile(const QString& fileName) {
    QFileInfo fileInfo(fileName);
    
    // Skip very small files (likely not media or documents)
    if (fileInfo.size() < 100) {
        return false;
    }
    
    // Skip hidden files
    if (fileInfo.isHidden()) {
        return false;
    }
    
    return true;
}

void FileScanner::stop() {
    m_stopRequested = true;
}
