#include "ContentComparator.h"
#include <QFile>
#include <QTextStream>
#include <QFileInfo>
#include <QDateTime>

ContentComparator::ContentComparator(QObject* parent)
    : QObject(parent) {
}

FileDifference ContentComparator::compareFiles(const QString& file1, const QString& file2) {
    FileDifference diff;
    
    QFileInfo info1(file1);
    QFileInfo info2(file2);
    
    // Check if files exist
    if (!info1.exists() || !info2.exists()) {
        diff.type = FileDifference::ContentDifferent;
        diff.description = "One or both files do not exist";
        return diff;
    }
    
    // Check size
    if (info1.size() != info2.size()) {
        diff.type = FileDifference::SizeDifferent;
        diff.description = QString("Size differs: %1 bytes vs %2 bytes")
            .arg(info1.size()).arg(info2.size());
        return diff;
    }
    
    // Check content
    if (!compareContent(file1, file2, diff.differingRanges)) {
        diff.type = FileDifference::ContentDifferent;
        diff.description = QString("Content differs at %1 location(s)")
            .arg(diff.differingRanges.size());
    } else {
        diff.type = FileDifference::Identical;
        diff.description = "Files are identical";
    }
    
    return diff;
}

bool ContentComparator::compareContent(const QString& file1, const QString& file2,
                                      QVector<QPair<qint64, qint64>>& differences) {
    QFile f1(file1);
    QFile f2(file2);
    
    if (!f1.open(QIODevice::ReadOnly) || !f2.open(QIODevice::ReadOnly)) {
        return false;
    }
    
    const qint64 bufferSize = 8192;
    qint64 offset = 0;
    qint64 diffStart = -1;
    bool inDifference = false;
    
    while (!f1.atEnd() && !f2.atEnd()) {
        QByteArray buffer1 = f1.read(bufferSize);
        QByteArray buffer2 = f2.read(bufferSize);
        
        int minSize = qMin(buffer1.size(), buffer2.size());
        
        for (int i = 0; i < minSize; ++i) {
            if (buffer1[i] != buffer2[i]) {
                if (!inDifference) {
                    diffStart = offset + i;
                    inDifference = true;
                }
            } else {
                if (inDifference) {
                    qint64 diffLength = (offset + i) - diffStart;
                    differences.append(qMakePair(diffStart, diffLength));
                    inDifference = false;
                    
                    // Limit number of differences tracked
                    if (differences.size() >= 100) {
                        return false;
                    }
                }
            }
        }
        
        offset += minSize;
        
        int progress = (offset * 100) / f1.size();
        emit comparisonProgress(progress);
    }
    
    // Handle final difference
    if (inDifference) {
        qint64 diffLength = offset - diffStart;
        differences.append(qMakePair(diffStart, diffLength));
    }
    
    emit comparisonCompleted();
    
    return differences.isEmpty();
}

QString ContentComparator::getDifferenceReport(const QString& file1, const QString& file2) {
    FileDifference diff = compareFiles(file1, file2);
    
    QString report;
    QTextStream stream(&report);
    
    stream << "=== File Comparison Report ===\n\n";
    stream << "File 1: " << file1 << "\n";
    stream << "File 2: " << file2 << "\n\n";
    
    QFileInfo info1(file1);
    QFileInfo info2(file2);
    
    stream << "Size: " << info1.size() << " vs " << info2.size() << " bytes\n";
    stream << "Modified: " << info1.lastModified().toString() << " vs " 
           << info2.lastModified().toString() << "\n\n";
    
    stream << "Result: " << diff.description << "\n\n";
    
    if (diff.type == FileDifference::ContentDifferent && !diff.differingRanges.isEmpty()) {
        stream << "Differences found at:\n";
        int count = qMin(diff.differingRanges.size(), 20);
        for (int i = 0; i < count; ++i) {
            const auto& range = diff.differingRanges[i];
            stream << QString("  Offset %1, Length %2 bytes\n")
                .arg(range.first).arg(range.second);
        }
        
        if (diff.differingRanges.size() > 20) {
            stream << QString("  ... and %1 more differences\n")
                .arg(diff.differingRanges.size() - 20);
        }
    }
    
    return report;
}

bool ContentComparator::isTextFile(const QString& filePath) {
    QStringList textExtensions = {
        "txt", "md", "xml", "html", "htm", "json", "csv",
        "log", "ini", "cfg", "conf", "sh", "bat", "ps1"
    };
    
    QFileInfo info(filePath);
    return textExtensions.contains(info.suffix().toLower());
}

QVector<QString> ContentComparator::getTextDifferences(const QString& file1, const QString& file2) {
    QVector<QString> differences;
    
    if (!isTextFile(file1) || !isTextFile(file2)) {
        differences.append("Files are not text files");
        return differences;
    }
    
    QFile f1(file1);
    QFile f2(file2);
    
    if (!f1.open(QIODevice::ReadOnly | QIODevice::Text) || 
        !f2.open(QIODevice::ReadOnly | QIODevice::Text)) {
        differences.append("Failed to open files");
        return differences;
    }
    
    QTextStream stream1(&f1);
    QTextStream stream2(&f2);
    
    int lineNum = 1;
    while (!stream1.atEnd() || !stream2.atEnd()) {
        QString line1 = stream1.readLine();
        QString line2 = stream2.readLine();
        
        if (line1 != line2) {
            differences.append(QString("Line %1:\n  File1: %2\n  File2: %3")
                .arg(lineNum).arg(line1).arg(line2));
        }
        
        lineNum++;
        
        // Limit differences shown
        if (differences.size() >= 50) {
            differences.append("... (more differences not shown)");
            break;
        }
    }
    
    return differences;
}

QVector<QPair<qint64, QByteArray>> ContentComparator::getBinaryDifferences(
    const QString& file1, const QString& file2, int maxDifferences) {
    
    QVector<QPair<qint64, QByteArray>> differences;
    
    QFile f1(file1);
    QFile f2(file2);
    
    if (!f1.open(QIODevice::ReadOnly) || !f2.open(QIODevice::ReadOnly)) {
        return differences;
    }
    
    const qint64 bufferSize = 8192;
    qint64 offset = 0;
    
    while (!f1.atEnd() && !f2.atEnd() && differences.size() < maxDifferences) {
        QByteArray buffer1 = f1.read(bufferSize);
        QByteArray buffer2 = f2.read(bufferSize);
        
        int minSize = qMin(buffer1.size(), buffer2.size());
        
        for (int i = 0; i < minSize; ++i) {
            if (buffer1[i] != buffer2[i]) {
                // Found a difference, record it
                QByteArray diffBytes;
                diffBytes.append(buffer1[i]);
                diffBytes.append(" -> ");
                diffBytes.append(buffer2[i]);
                
                differences.append(qMakePair(offset + i, diffBytes));
                
                if (differences.size() >= maxDifferences) {
                    break;
                }
            }
        }
        
        offset += minSize;
    }
    
    return differences;
}
