#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTreeWidget>
#include <QPushButton>
#include <QLabel>
#include <QProgressBar>
#include <QTextEdit>
#include <QSplitter>
#include <memory>
#include "FileScanner.h"
#include "DuplicateDetector.h"
#include "ContentComparator.h"
#include "FileManager.h"

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow();

private slots:
    void onSelectFolder();
    void onScanCompleted(int totalFiles);
    void onDetectionCompleted(int duplicateGroups);
    void onTreeItemClicked(QTreeWidgetItem* item, int column);
    void onTreeItemDoubleClicked(QTreeWidgetItem* item, int column);
    void onCompareSelected();
    void onDeleteSelected();
    void onMergeSelected();
    void onOpenSelected();
    void onScanProgress(int filesFound);
    void onHashingProgress(int current, int total);
    
private:
    void setupUI();
    void createMenuBar();
    void createToolBar();
    void populateDuplicatesTree();
    void showFileDifferences(const QString& file1, const QString& file2);
    void updateStatusBar(const QString& message);
    void openFile(const QString& filePath);
    void openWithVLC(const QString& filePath);
    void openWithDefaultApp(const QString& filePath);
    QString findVLCPath();
    QString getFileTypeDescription(const QString& filePath);
    
    // UI Components
    QTreeWidget* m_duplicatesTree;
    QTextEdit* m_differenceView;
    QPushButton* m_selectFolderBtn;
    QPushButton* m_compareBtn;
    QPushButton* m_deleteBtn;
    QPushButton* m_mergeBtn;
    QPushButton* m_openBtn;
    QLabel* m_statusLabel;
    QProgressBar* m_progressBar;
    QSplitter* m_mainSplitter;
    
    // Core components
    std::unique_ptr<FileScanner> m_scanner;
    std::unique_ptr<DuplicateDetector> m_detector;
    std::unique_ptr<ContentComparator> m_comparator;
    std::unique_ptr<FileManager> m_fileManager;
    
    QString m_currentFolder;
    QString m_vlcPath;
};

#endif // MAINWINDOW_H
