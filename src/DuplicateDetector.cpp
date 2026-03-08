#include "DuplicateDetector.h"
#include <QFile>
#include <QCryptographicHash>
#include <QDebug>

DuplicateDetector::DuplicateDetector(QObject* parent)
    : QObject(parent), m_stopRequested(false) {
}

void DuplicateDetector::detectDuplicates(const std::vector<std::shared_ptr<FileItem>>& files) {
    m_duplicateGroups.clear();
    m_sizeGroups.clear();
    m_stopRequested = false;
    
    emit detectionStarted();
    
    if (files.empty()) {
        emit detectionCompleted(0);
        return;
    }
    
    // Step 1: Group files by size (fast pre-filter)
    groupBySize(files);
    
    // Step 2: Calculate hashes for files with same size
    groupByHash();
    
    // Step 3: Verify content for files with same hash
    if (!m_stopRequested) {
        verifyContent();
    }
    
    if (!m_stopRequested) {
        emit detectionCompleted(m_duplicateGroups.size());
    }
}

void DuplicateDetector::groupBySize(const std::vector<std::shared_ptr<FileItem>>& files) {
    for (const auto& file : files) {
        if (m_stopRequested) break;
        
        qint64 size = file->getSize();
        m_sizeGroups[size].append(file);
    }
    
    // Remove groups with only one file
    QList<qint64> sizesToRemove;
    for (auto it = m_sizeGroups.begin(); it != m_sizeGroups.end(); ++it) {
        if (it.value().size() < 2) {
            sizesToRemove.append(it.key());
        }
    }
    
    for (qint64 size : sizesToRemove) {
        m_sizeGroups.remove(size);
    }
}

void DuplicateDetector::groupByHash() {
    QMap<QString, DuplicateGroup> hashGroups;
    
    int totalFiles = 0;
    for (const auto& group : m_sizeGroups) {
        totalFiles += group.size();
    }
    
    int processedFiles = 0;
    
    for (auto it = m_sizeGroups.begin(); it != m_sizeGroups.end(); ++it) {
        if (m_stopRequested) break;
        
        qint64 size = it.key();
        const QVector<std::shared_ptr<FileItem>>& files = it.value();
        
        for (const auto& file : files) {
            if (m_stopRequested) break;
            
            QString hash = calculateFileHash(file->getPath());
            file->setHash(hash);
            
            if (!hashGroups.contains(hash)) {
                DuplicateGroup group;
                group.size = size;
                group.hash = hash;
                group.contentIdentical = true; // Will verify later
                hashGroups[hash] = group;
            }
            
            hashGroups[hash].files.append(file);
            
            processedFiles++;
            if (processedFiles % 50 == 0) {
                emit hashingProgress(processedFiles, totalFiles);
            }
        }
    }
    
    // Convert to vector and filter groups with < 2 files
    for (const auto& group : hashGroups) {
        if (group.files.size() >= 2) {
            m_duplicateGroups.append(group);
        }
    }
}

QString DuplicateDetector::calculateFileHash(const QString& filePath) {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        return QString();
    }
    
    QCryptographicHash hash(QCryptographicHash::Sha256);
    
    // For large files, hash first 1MB, last 1MB, and middle 1MB
    qint64 fileSize = file.size();
    const qint64 blockSize = 1024 * 1024; // 1MB
    
    if (fileSize <= blockSize * 3) {
        // Small file, hash everything
        hash.addData(&file);
    } else {
        // Large file, hash strategic parts
        // First block
        QByteArray firstBlock = file.read(blockSize);
        hash.addData(firstBlock);
        
        // Middle block
        file.seek(fileSize / 2 - blockSize / 2);
        QByteArray middleBlock = file.read(blockSize);
        hash.addData(middleBlock);
        
        // Last block
        file.seek(fileSize - blockSize);
        QByteArray lastBlock = file.read(blockSize);
        hash.addData(lastBlock);
    }
    
    file.close();
    return QString(hash.result().toHex());
}

void DuplicateDetector::verifyContent() {
    int totalGroups = m_duplicateGroups.size();
    int processedGroups = 0;
    
    for (DuplicateGroup& group : m_duplicateGroups) {
        if (m_stopRequested) break;
        
        // Compare first file with all others
        if (group.files.size() >= 2) {
            QString firstFile = group.files[0]->getPath();
            
            for (int i = 1; i < group.files.size(); ++i) {
                if (!compareFiles(firstFile, group.files[i]->getPath())) {
                    group.contentIdentical = false;
                    break;
                }
            }
        }
        
        processedGroups++;
        emit comparisonProgress(processedGroups, totalGroups);
    }
}

bool DuplicateDetector::compareFiles(const QString& file1, const QString& file2) {
    QFile f1(file1);
    QFile f2(file2);
    
    if (!f1.open(QIODevice::ReadOnly) || !f2.open(QIODevice::ReadOnly)) {
        return false;
    }
    
    if (f1.size() != f2.size()) {
        return false;
    }
    
    const qint64 bufferSize = 8192;
    QByteArray buffer1, buffer2;
    
    while (!f1.atEnd() && !f2.atEnd()) {
        buffer1 = f1.read(bufferSize);
        buffer2 = f2.read(bufferSize);
        
        if (buffer1 != buffer2) {
            return false;
        }
    }
    
    return true;
}

void DuplicateDetector::stop() {
    m_stopRequested = true;
}
