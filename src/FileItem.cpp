#include "FileItem.h"

FileItem::FileItem(const QString& path) 
    : m_path(path) {
    QFileInfo fileInfo(path);
    m_fileName = fileInfo.fileName();
    m_size = fileInfo.size();
    m_modifiedTime = fileInfo.lastModified();
}

bool FileItem::isMediaFile() const {
    static QStringList mediaExtensions = {
        "mp4", "avi", "mkv", "mov", "wmv", "flv", "webm", "m4v", "mpg", "mpeg",
        "mp3", "wav", "flac", "aac", "ogg", "wma", "m4a",
        "jpg", "jpeg", "png", "gif", "bmp", "tiff", "tif", "webp", "svg", "ico",
        "raw", "cr2", "nef", "arw", "dng"
    };
    
    QFileInfo fileInfo(m_path);
    QString ext = fileInfo.suffix().toLower();
    return mediaExtensions.contains(ext);
}

bool FileItem::isDocumentFile() const {
    static QStringList docExtensions = {
        "pdf", "doc", "docx", "txt", "rtf", "odt",
        "xls", "xlsx", "ods", "csv",
        "ppt", "pptx", "odp",
        "html", "htm", "xml", "json", "md"
    };
    
    QFileInfo fileInfo(m_path);
    QString ext = fileInfo.suffix().toLower();
    return docExtensions.contains(ext);
}
