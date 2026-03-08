#ifndef FILEITEM_H
#define FILEITEM_H

#include <QString>
#include <QDateTime>
#include <QFileInfo>
#include <memory>

class FileItem {
public:
    FileItem(const QString& path);
    
    QString getPath() const { return m_path; }
    QString getFileName() const { return m_fileName; }
    qint64 getSize() const { return m_size; }
    QString getHash() const { return m_hash; }
    QDateTime getModifiedTime() const { return m_modifiedTime; }
    
    void setHash(const QString& hash) { m_hash = hash; }
    
    bool isMediaFile() const;
    bool isDocumentFile() const;
    
private:
    QString m_path;
    QString m_fileName;
    qint64 m_size;
    QString m_hash;
    QDateTime m_modifiedTime;
};

#endif // FILEITEM_H
