#ifndef FILEMANAGER_H
#define FILEMANAGER_H

#include <QObject>
#include <QString>
#include <QVector>

class FileManager : public QObject {
    Q_OBJECT

public:
    explicit FileManager(QObject* parent = nullptr);
    
    bool deleteFile(const QString& filePath);
    bool deleteFiles(const QVector<QString>& filePaths);
    
    bool mergeFiles(const QString& sourcePath, const QString& targetPath, bool deleteSource = false);
    
    bool moveToRecycleBin(const QString& filePath);
    bool moveToRecycleBin(const QVector<QString>& filePaths);
    
    QString getLastError() const { return m_lastError; }
    
signals:
    void operationStarted(const QString& operation);
    void operationProgress(int current, int total);
    void operationCompleted(bool success);
    void operationFailed(const QString& error);
    
private:
    bool safeDelete(const QString& filePath);
    bool createBackup(const QString& filePath);
    
    QString m_lastError;
};

#endif // FILEMANAGER_H
