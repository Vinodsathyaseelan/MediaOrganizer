#include "FileManager.h"
#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QDebug>

#ifdef Q_OS_WIN
#include <windows.h>
#include <shellapi.h>
#endif

FileManager::FileManager(QObject* parent)
    : QObject(parent) {
}

bool FileManager::deleteFile(const QString& filePath) {
    QVector<QString> files;
    files.append(filePath);
    return deleteFiles(files);
}

bool FileManager::deleteFiles(const QVector<QString>& filePaths) {
    emit operationStarted("Deleting files");
    
    int total = filePaths.size();
    int current = 0;
    bool allSuccess = true;
    
    for (const QString& filePath : filePaths) {
        if (!safeDelete(filePath)) {
            m_lastError = QString("Failed to delete: %1").arg(filePath);
            emit operationFailed(m_lastError);
            allSuccess = false;
        }
        
        current++;
        emit operationProgress(current, total);
    }
    
    emit operationCompleted(allSuccess);
    return allSuccess;
}

bool FileManager::safeDelete(const QString& filePath) {
    QFile file(filePath);
    
    if (!file.exists()) {
        m_lastError = "File does not exist: " + filePath;
        return false;
    }
    
    // Create backup before deletion (optional)
    // createBackup(filePath);
    
    if (!file.remove()) {
        m_lastError = "Failed to delete file: " + file.errorString();
        return false;
    }
    
    return true;
}

bool FileManager::mergeFiles(const QString& sourcePath, const QString& targetPath, bool deleteSource) {
    emit operationStarted("Merging files");
    
    QFileInfo sourceInfo(sourcePath);
    QFileInfo targetInfo(targetPath);
    
    if (!sourceInfo.exists()) {
        m_lastError = "Source file does not exist: " + sourcePath;
        emit operationFailed(m_lastError);
        return false;
    }
    
    if (!targetInfo.exists()) {
        m_lastError = "Target file does not exist: " + targetPath;
        emit operationFailed(m_lastError);
        return false;
    }
    
    // If files are identical, just delete the source
    if (sourceInfo.size() == targetInfo.size()) {
        QFile sf(sourcePath);
        QFile tf(targetPath);
        
        if (sf.open(QIODevice::ReadOnly) && tf.open(QIODevice::ReadOnly)) {
            QByteArray sourceData = sf.readAll();
            QByteArray targetData = tf.readAll();
            sf.close();
            tf.close();
            
            if (sourceData == targetData && deleteSource) {
                bool success = safeDelete(sourcePath);
                emit operationCompleted(success);
                return success;
            }
        }
    }
    
    // For different files, keep both but we could implement merge logic
    m_lastError = "Files are not identical, merge not performed";
    emit operationFailed(m_lastError);
    return false;
}

bool FileManager::moveToRecycleBin(const QString& filePath) {
    QVector<QString> files;
    files.append(filePath);
    return moveToRecycleBin(files);
}

bool FileManager::moveToRecycleBin(const QVector<QString>& filePaths) {
#ifdef Q_OS_WIN
    emit operationStarted("Moving to recycle bin");
    
    int total = filePaths.size();
    int current = 0;
    bool allSuccess = true;
    
    for (const QString& filePath : filePaths) {
        // Convert to native path format
        QString nativePath = QDir::toNativeSeparators(filePath);
        
        // Add double null terminator
        std::wstring wPath = nativePath.toStdWString();
        wPath.push_back(L'\0');
        wPath.push_back(L'\0');
        
        SHFILEOPSTRUCTW fileOp = {};
        fileOp.wFunc = FO_DELETE;
        fileOp.pFrom = wPath.c_str();
        fileOp.fFlags = FOF_ALLOWUNDO | FOF_NO_UI | FOF_NOCONFIRMATION;
        
        int result = SHFileOperationW(&fileOp);
        
        if (result != 0) {
            m_lastError = QString("Failed to move to recycle bin: %1").arg(filePath);
            emit operationFailed(m_lastError);
            allSuccess = false;
        }
        
        current++;
        emit operationProgress(current, total);
    }
    
    emit operationCompleted(allSuccess);
    return allSuccess;
#else
    // For non-Windows platforms, fallback to regular delete
    return deleteFiles(filePaths);
#endif
}

bool FileManager::createBackup(const QString& filePath) {
    QFileInfo fileInfo(filePath);
    QString backupPath = fileInfo.absolutePath() + "/" + 
                        fileInfo.baseName() + "_backup." + 
                        fileInfo.suffix();
    
    return QFile::copy(filePath, backupPath);
}
