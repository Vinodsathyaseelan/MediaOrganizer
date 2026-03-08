#ifndef CONTENTCOMPARATOR_H
#define CONTENTCOMPARATOR_H

#include <QObject>
#include <QString>
#include <QVector>

struct FileDifference {
    enum DifferenceType {
        Identical,
        SizeDifferent,
        ContentDifferent,
        MetadataDifferent
    };
    
    DifferenceType type;
    QString description;
    QVector<QPair<qint64, qint64>> differingRanges; // offset, length
};

class ContentComparator : public QObject {
    Q_OBJECT

public:
    explicit ContentComparator(QObject* parent = nullptr);
    
    FileDifference compareFiles(const QString& file1, const QString& file2);
    QString getDifferenceReport(const QString& file1, const QString& file2);
    
    // For text files, get line-by-line differences
    QVector<QString> getTextDifferences(const QString& file1, const QString& file2);
    
    // For binary files, get byte-level differences
    QVector<QPair<qint64, QByteArray>> getBinaryDifferences(
        const QString& file1, 
        const QString& file2,
        int maxDifferences = 100
    );
    
signals:
    void comparisonProgress(int percentage);
    void comparisonCompleted();
    
private:
    bool isTextFile(const QString& filePath);
    bool compareContent(const QString& file1, const QString& file2, 
                       QVector<QPair<qint64, qint64>>& differences);
};

#endif // CONTENTCOMPARATOR_H
