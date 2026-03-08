#ifndef DUPLICATEDETECTOR_H
#define DUPLICATEDETECTOR_H

#include <QObject>
#include <QString>
#include <QMap>
#include <QVector>
#include <memory>
#include "FileItem.h"

struct DuplicateGroup {
    qint64 size;
    QString hash;
    QVector<std::shared_ptr<FileItem>> files;
    bool contentIdentical;
};

class DuplicateDetector : public QObject {
    Q_OBJECT

public:
    explicit DuplicateDetector(QObject* parent = nullptr);
    
    void detectDuplicates(const std::vector<std::shared_ptr<FileItem>>& files);
    void stop();
    
    const QVector<DuplicateGroup>& getDuplicateGroups() const { return m_duplicateGroups; }
    
signals:
    void detectionStarted();
    void hashingProgress(int current, int total);
    void comparisonProgress(int current, int total);
    void detectionCompleted(int duplicateGroups);
    void detectionError(const QString& error);
    
private:
    QString calculateFileHash(const QString& filePath);
    void groupBySize(const std::vector<std::shared_ptr<FileItem>>& files);
    void groupByHash();
    void verifyContent();
    bool compareFiles(const QString& file1, const QString& file2);
    
    QMap<qint64, QVector<std::shared_ptr<FileItem>>> m_sizeGroups;
    QVector<DuplicateGroup> m_duplicateGroups;
    bool m_stopRequested;
};

#endif // DUPLICATEDETECTOR_H
