#include "MainWindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFileDialog>
#include <QMenuBar>
#include <QToolBar>
#include <QStatusBar>
#include <QMessageBox>
#include <QHeaderView>
#include <QTreeWidgetItemIterator>
#include <QProcess>
#include <QDesktopServices>
#include <QUrl>
#include <QDir>
#include <QFileInfo>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent) {
    
    // Initialize core components
    m_scanner = std::make_unique<FileScanner>(this);
    m_detector = std::make_unique<DuplicateDetector>(this);
    m_comparator = std::make_unique<ContentComparator>(this);
    m_fileManager = std::make_unique<FileManager>(this);
    
    setupUI();
    createMenuBar();
    createToolBar();
    
    // Connect signals
    connect(m_scanner.get(), &FileScanner::scanProgress, 
            this, &MainWindow::onScanProgress);
    connect(m_scanner.get(), &FileScanner::scanCompleted, 
            this, &MainWindow::onScanCompleted);
    connect(m_detector.get(), &DuplicateDetector::hashingProgress, 
            this, &MainWindow::onHashingProgress);
    connect(m_detector.get(), &DuplicateDetector::detectionCompleted, 
            this, &MainWindow::onDetectionCompleted);
    
    // Find VLC player
    m_vlcPath = findVLCPath();
    if (!m_vlcPath.isEmpty()) {
        updateStatusBar("Ready - VLC found at: " + m_vlcPath);
    } else {
        updateStatusBar("Ready - VLC not found, will use default applications");
    }
}

MainWindow::~MainWindow() {
}

void MainWindow::setupUI() {
    // Central widget
    QWidget* centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);
    
    // Main layout
    QVBoxLayout* mainLayout = new QVBoxLayout(centralWidget);
    
    // Top control panel
    QHBoxLayout* controlLayout = new QHBoxLayout();
    
    m_selectFolderBtn = new QPushButton("Select Folder", this);
    m_selectFolderBtn->setIcon(style()->standardIcon(QStyle::SP_DirIcon));
    connect(m_selectFolderBtn, &QPushButton::clicked, this, &MainWindow::onSelectFolder);
    
    m_compareBtn = new QPushButton("Compare Selected", this);
    m_compareBtn->setEnabled(false);
    connect(m_compareBtn, &QPushButton::clicked, this, &MainWindow::onCompareSelected);
    
    m_deleteBtn = new QPushButton("Delete Selected", this);
    m_deleteBtn->setIcon(style()->standardIcon(QStyle::SP_TrashIcon));
    m_deleteBtn->setEnabled(false);
    connect(m_deleteBtn, &QPushButton::clicked, this, &MainWindow::onDeleteSelected);
    
    m_mergeBtn = new QPushButton("Merge Selected", this);
    m_mergeBtn->setEnabled(false);
    connect(m_mergeBtn, &QPushButton::clicked, this, &MainWindow::onMergeSelected);
    
    m_openBtn = new QPushButton("Open/Play Selected", this);
    m_openBtn->setIcon(style()->standardIcon(QStyle::SP_MediaPlay));
    m_openBtn->setEnabled(false);
    connect(m_openBtn, &QPushButton::clicked, this, &MainWindow::onOpenSelected);
    
    controlLayout->addWidget(m_selectFolderBtn);
    controlLayout->addWidget(m_openBtn);
    controlLayout->addWidget(m_compareBtn);
    controlLayout->addWidget(m_deleteBtn);
    controlLayout->addWidget(m_mergeBtn);
    controlLayout->addStretch();
    
    mainLayout->addLayout(controlLayout);
    
    // Splitter for tree and difference view
    m_mainSplitter = new QSplitter(Qt::Vertical, this);
    
    // Duplicates tree widget
    m_duplicatesTree = new QTreeWidget(this);
    m_duplicatesTree->setHeaderLabels(QStringList() 
        << "File/Group" << "Size" << "Hash" << "Status" << "Path");
    m_duplicatesTree->setColumnWidth(0, 300);
    m_duplicatesTree->setColumnWidth(1, 100);
    m_duplicatesTree->setColumnWidth(2, 150);
    m_duplicatesTree->setColumnWidth(3, 100);
    m_duplicatesTree->setAlternatingRowColors(true);
    m_duplicatesTree->setSelectionMode(QAbstractItemView::ExtendedSelection);
    connect(m_duplicatesTree, &QTreeWidget::itemClicked, 
            this, &MainWindow::onTreeItemClicked);
    connect(m_duplicatesTree, &QTreeWidget::itemDoubleClicked, 
            this, &MainWindow::onTreeItemDoubleClicked);
    
    // Difference view
    m_differenceView = new QTextEdit(this);
    m_differenceView->setReadOnly(true);
    m_differenceView->setFont(QFont("Courier New", 9));
    m_differenceView->setPlaceholderText(
        "Select files from the tree above to compare their contents.\n"
        "Select two files and click 'Compare Selected' to see differences."
    );
    
    m_mainSplitter->addWidget(m_duplicatesTree);
    m_mainSplitter->addWidget(m_differenceView);
    m_mainSplitter->setStretchFactor(0, 2);
    m_mainSplitter->setStretchFactor(1, 1);
    
    mainLayout->addWidget(m_mainSplitter);
    
    // Progress bar
    m_progressBar = new QProgressBar(this);
    m_progressBar->setVisible(false);
    mainLayout->addWidget(m_progressBar);
    
    // Status bar
    m_statusLabel = new QLabel("Ready", this);
    statusBar()->addWidget(m_statusLabel, 1);
}

void MainWindow::createMenuBar() {
    QMenuBar* menuBar = new QMenuBar(this);
    setMenuBar(menuBar);
    
    // File menu
    QMenu* fileMenu = menuBar->addMenu("&File");
    
    QAction* selectAction = fileMenu->addAction("&Select Folder...");
    selectAction->setShortcut(QKeySequence("Ctrl+O"));
    connect(selectAction, &QAction::triggered, this, &MainWindow::onSelectFolder);
    
    fileMenu->addSeparator();
    
    QAction* exitAction = fileMenu->addAction("E&xit");
    exitAction->setShortcut(QKeySequence("Ctrl+Q"));
    connect(exitAction, &QAction::triggered, this, &QWidget::close);
    
    // Edit menu
    QMenu* editMenu = menuBar->addMenu("&Edit");
    
    QAction* openAction = editMenu->addAction("&Open/Play Selected");
    openAction->setShortcut(QKeySequence("Ctrl+P"));
    connect(openAction, &QAction::triggered, this, &MainWindow::onOpenSelected);
    
    editMenu->addSeparator();
    
    QAction* compareAction = editMenu->addAction("&Compare Selected");
    compareAction->setShortcut(QKeySequence("Ctrl+C"));
    connect(compareAction, &QAction::triggered, this, &MainWindow::onCompareSelected);
    
    QAction* deleteAction = editMenu->addAction("&Delete Selected");
    deleteAction->setShortcut(QKeySequence("Delete"));
    connect(deleteAction, &QAction::triggered, this, &MainWindow::onDeleteSelected);
    
    // Help menu
    QMenu* helpMenu = menuBar->addMenu("&Help");
    
    QAction* aboutAction = helpMenu->addAction("&About");
    connect(aboutAction, &QAction::triggered, [this]() {
        QString vlcStatus = m_vlcPath.isEmpty() ? 
            "VLC: Not found (using default apps)" : 
            "VLC: Found";
        
        QMessageBox::about(this, "About MediaOrganizer",
            "MediaOrganizer v1.0\n\n"
            "A tool for finding and managing duplicate media files and documents.\n\n"
            "Features:\n"
            "- Recursive folder scanning\n"
            "- Hash-based duplicate detection\n"
            "- Content comparison\n"
            "- File merge and delete operations\n"
            "- VLC media player integration\n"
            "- Auto-open files with appropriate apps\n\n" +
            vlcStatus);
    });
}

void MainWindow::createToolBar() {
    QToolBar* toolBar = addToolBar("Main Toolbar");
    toolBar->setMovable(false);
    
    toolBar->addAction(style()->standardIcon(QStyle::SP_DirIcon), 
                      "Select Folder", this, &MainWindow::onSelectFolder);
    toolBar->addSeparator();
    toolBar->addAction(style()->standardIcon(QStyle::SP_MediaPlay), 
                      "Open/Play", this, &MainWindow::onOpenSelected);
    toolBar->addAction(style()->standardIcon(QStyle::SP_FileDialogDetailedView), 
                      "Compare", this, &MainWindow::onCompareSelected);
    toolBar->addAction(style()->standardIcon(QStyle::SP_TrashIcon), 
                      "Delete", this, &MainWindow::onDeleteSelected);
}

void MainWindow::onSelectFolder() {
    QString folder = QFileDialog::getExistingDirectory(
        this, "Select Folder to Scan", m_currentFolder);
    
    if (folder.isEmpty()) {
        return;
    }
    
    m_currentFolder = folder;
    m_duplicatesTree->clear();
    m_differenceView->clear();
    
    updateStatusBar("Scanning folder: " + folder);
    m_progressBar->setVisible(true);
    m_progressBar->setMaximum(0); // Indeterminate
    
    // Disable buttons during scan
    m_selectFolderBtn->setEnabled(false);
    
    // Start scanning
    m_scanner->scanDirectory(folder);
}

void MainWindow::onScanProgress(int filesFound) {
    updateStatusBar(QString("Scanning... Found %1 files").arg(filesFound));
}

void MainWindow::onScanCompleted(int totalFiles) {
    updateStatusBar(QString("Scan complete. Found %1 files. Detecting duplicates...").arg(totalFiles));
    
    // Start duplicate detection
    m_detector->detectDuplicates(m_scanner->getFiles());
}

void MainWindow::onHashingProgress(int current, int total) {
    m_progressBar->setMaximum(total);
    m_progressBar->setValue(current);
    updateStatusBar(QString("Hashing files... %1/%2").arg(current).arg(total));
}

void MainWindow::onDetectionCompleted(int duplicateGroups) {
    m_progressBar->setVisible(false);
    m_selectFolderBtn->setEnabled(true);
    
    updateStatusBar(QString("Detection complete. Found %1 duplicate group(s)").arg(duplicateGroups));
    
    // Populate the tree
    populateDuplicatesTree();
    
    if (duplicateGroups == 0) {
        QMessageBox::information(this, "No Duplicates", 
            "No duplicate files were found in the selected folder.");
    }
}

void MainWindow::populateDuplicatesTree() {
    m_duplicatesTree->clear();
    
    const auto& groups = m_detector->getDuplicateGroups();
    
    for (int i = 0; i < groups.size(); ++i) {
        const auto& group = groups[i];
        
        // Create group item
        QTreeWidgetItem* groupItem = new QTreeWidgetItem(m_duplicatesTree);
        groupItem->setText(0, QString("Group %1 (%2 files)").arg(i + 1).arg(group.files.size()));
        groupItem->setText(1, QString("%1 KB").arg(group.size / 1024.0, 0, 'f', 2));
        groupItem->setText(2, group.hash.left(16) + "...");
        groupItem->setText(3, group.contentIdentical ? "Identical" : "Different");
        groupItem->setExpanded(true);
        
        // Set color based on status
        if (group.contentIdentical) {
            groupItem->setForeground(3, QBrush(Qt::darkGreen));
        } else {
            groupItem->setForeground(3, QBrush(Qt::darkRed));
        }
        
        // Add file items
        for (const auto& file : group.files) {
            QTreeWidgetItem* fileItem = new QTreeWidgetItem(groupItem);
            fileItem->setText(0, file->getFileName());
            fileItem->setText(1, QString("%1 KB").arg(file->getSize() / 1024.0, 0, 'f', 2));
            fileItem->setText(2, file->getHash().left(16) + "...");
            fileItem->setText(3, file->isMediaFile() ? "Media" : "Document");
            fileItem->setText(4, file->getPath());
            fileItem->setData(0, Qt::UserRole, file->getPath());
        }
    }
    
    m_duplicatesTree->header()->resizeSections(QHeaderView::ResizeToContents);
}

void MainWindow::onTreeItemClicked(QTreeWidgetItem* item, int column) {
    Q_UNUSED(column);
    
    // Get selected items
    QList<QTreeWidgetItem*> selectedItems = m_duplicatesTree->selectedItems();
    
    // Enable/disable buttons based on selection
    m_compareBtn->setEnabled(selectedItems.size() == 2);
    m_deleteBtn->setEnabled(!selectedItems.isEmpty());
    m_mergeBtn->setEnabled(selectedItems.size() >= 2);
    m_openBtn->setEnabled(!selectedItems.isEmpty());
    
    // If clicking on a file item, show its info
    if (item->parent() != nullptr) {
        QString filePath = item->data(0, Qt::UserRole).toString();
        if (!filePath.isEmpty()) {
            QFileInfo info(filePath);
            QString infoText = QString(
                "File: %1\n"
                "Path: %2\n"
                "Size: %3 bytes\n"
                "Modified: %4\n"
            ).arg(info.fileName())
             .arg(info.absoluteFilePath())
             .arg(info.size())
             .arg(info.lastModified().toString());
            
            m_differenceView->setPlainText(infoText);
        }
    }
}

void MainWindow::onCompareSelected() {
    QList<QTreeWidgetItem*> selectedItems = m_duplicatesTree->selectedItems();
    
    if (selectedItems.size() != 2) {
        QMessageBox::warning(this, "Invalid Selection", 
            "Please select exactly 2 files to compare.");
        return;
    }
    
    QString file1 = selectedItems[0]->data(0, Qt::UserRole).toString();
    QString file2 = selectedItems[1]->data(0, Qt::UserRole).toString();
    
    if (file1.isEmpty() || file2.isEmpty()) {
        QMessageBox::warning(this, "Invalid Selection", 
            "Please select file items, not group items.");
        return;
    }
    
    showFileDifferences(file1, file2);
}

void MainWindow::showFileDifferences(const QString& file1, const QString& file2) {
    updateStatusBar("Comparing files...");
    m_progressBar->setVisible(true);
    m_progressBar->setMaximum(100);
    m_progressBar->setValue(0);
    
    QString report = m_comparator->getDifferenceReport(file1, file2);
    m_differenceView->setPlainText(report);
    
    m_progressBar->setVisible(false);
    updateStatusBar("Comparison complete");
}

void MainWindow::onDeleteSelected() {
    QList<QTreeWidgetItem*> selectedItems = m_duplicatesTree->selectedItems();
    
    if (selectedItems.isEmpty()) {
        return;
    }
    
    QVector<QString> filesToDelete;
    
    for (QTreeWidgetItem* item : selectedItems) {
        // Only delete file items, not group items
        if (item->parent() != nullptr) {
            QString filePath = item->data(0, Qt::UserRole).toString();
            if (!filePath.isEmpty()) {
                filesToDelete.append(filePath);
            }
        }
    }
    
    if (filesToDelete.isEmpty()) {
        QMessageBox::warning(this, "Invalid Selection", 
            "Please select file items to delete.");
        return;
    }
    
    QString fileList;
    for (const QString& file : filesToDelete) {
        fileList += "- " + QFileInfo(file).fileName() + "\n";
    }
    
    QMessageBox::StandardButton reply = QMessageBox::question(
        this, "Confirm Deletion",
        QString("Are you sure you want to delete %1 file(s)?\n\n%2")
            .arg(filesToDelete.size()).arg(fileList),
        QMessageBox::Yes | QMessageBox::No);
    
    if (reply == QMessageBox::Yes) {
        bool success = m_fileManager->moveToRecycleBin(filesToDelete);
        
        if (success) {
            QMessageBox::information(this, "Success", 
                QString("Successfully deleted %1 file(s)").arg(filesToDelete.size()));
            
            // Remove deleted items from tree
            for (QTreeWidgetItem* item : selectedItems) {
                if (item->parent() != nullptr) {
                    delete item;
                }
            }
        } else {
            QMessageBox::critical(this, "Error", 
                QString("Failed to delete files: %1").arg(m_fileManager->getLastError()));
        }
    }
}

void MainWindow::onMergeSelected() {
    QList<QTreeWidgetItem*> selectedItems = m_duplicatesTree->selectedItems();
    
    if (selectedItems.size() < 2) {
        QMessageBox::warning(this, "Invalid Selection", 
            "Please select at least 2 files to merge.");
        return;
    }
    
    QVector<QString> filesToMerge;
    
    for (QTreeWidgetItem* item : selectedItems) {
        if (item->parent() != nullptr) {
            QString filePath = item->data(0, Qt::UserRole).toString();
            if (!filePath.isEmpty()) {
                filesToMerge.append(filePath);
            }
        }
    }
    
    if (filesToMerge.size() < 2) {
        QMessageBox::warning(this, "Invalid Selection", 
            "Please select file items to merge.");
        return;
    }
    
    QString message = QString(
        "Merge operation will keep the first file and delete duplicates.\n\n"
        "Keep: %1\n"
        "Delete: %2 duplicate(s)\n\n"
        "Continue?")
        .arg(QFileInfo(filesToMerge[0]).fileName())
        .arg(filesToMerge.size() - 1);
    
    QMessageBox::StandardButton reply = QMessageBox::question(
        this, "Confirm Merge", message,
        QMessageBox::Yes | QMessageBox::No);
    
    if (reply == QMessageBox::Yes) {
        QString keepFile = filesToMerge[0];
        QVector<QString> deleteFiles;
        
        for (int i = 1; i < filesToMerge.size(); ++i) {
            deleteFiles.append(filesToMerge[i]);
        }
        
        bool success = m_fileManager->moveToRecycleBin(deleteFiles);
        
        if (success) {
            QMessageBox::information(this, "Success", 
                QString("Successfully merged files. Kept: %1")
                    .arg(QFileInfo(keepFile).fileName()));
        } else {
            QMessageBox::critical(this, "Error", 
                QString("Failed to merge files: %1").arg(m_fileManager->getLastError()));
        }
    }
}

void MainWindow::onTreeItemDoubleClicked(QTreeWidgetItem* item, int column) {
    Q_UNUSED(column);
    
    // Only open file items, not group items
    if (item->parent() != nullptr) {
        QString filePath = item->data(0, Qt::UserRole).toString();
        if (!filePath.isEmpty()) {
            openFile(filePath);
        }
    }
}

void MainWindow::onOpenSelected() {
    QList<QTreeWidgetItem*> selectedItems = m_duplicatesTree->selectedItems();
    
    if (selectedItems.isEmpty()) {
        return;
    }
    
    // Open the first selected file
    for (QTreeWidgetItem* item : selectedItems) {
        if (item->parent() != nullptr) {
            QString filePath = item->data(0, Qt::UserRole).toString();
            if (!filePath.isEmpty()) {
                openFile(filePath);
                break; // Only open first file
            }
        }
    }
}

void MainWindow::openFile(const QString& filePath) {
    if (!QFileInfo::exists(filePath)) {
        QMessageBox::warning(this, "File Not Found", 
            "The selected file no longer exists:\n" + filePath);
        return;
    }
    
    QFileInfo fileInfo(filePath);
    QString ext = fileInfo.suffix().toLower();
    
    // Video and audio files - use VLC if available
    QStringList videoAudioExts = {
        "mp4", "avi", "mkv", "mov", "wmv", "flv", "webm", "m4v", "mpg", "mpeg",
        "mp3", "wav", "flac", "aac", "ogg", "wma", "m4a"
    };
    
    if (videoAudioExts.contains(ext)) {
        if (!m_vlcPath.isEmpty()) {
            openWithVLC(filePath);
            updateStatusBar("Opening in VLC: " + fileInfo.fileName());
        } else {
            openWithDefaultApp(filePath);
            updateStatusBar("Opening with default app: " + fileInfo.fileName());
        }
    }
    // Images - use default photo viewer
    else if (fileInfo.suffix().toLower().contains(QRegExp("^(jpg|jpeg|png|gif|bmp|tiff|tif|webp|svg|ico|raw|cr2|nef|arw|dng)$"))) {
        openWithDefaultApp(filePath);
        updateStatusBar("Opening image: " + fileInfo.fileName());
    }
    // Documents - use default app
    else {
        openWithDefaultApp(filePath);
        updateStatusBar("Opening document: " + fileInfo.fileName());
    }
}

void MainWindow::openWithVLC(const QString& filePath) {
    QStringList arguments;
    
    // Use native file path and ensure proper handling
    QString nativePath = QDir::toNativeSeparators(filePath);
    
    // VLC command line options for immediate playback
    arguments << "--started-from-file";  // Indicates file was passed from external app
    arguments << "--no-playlist-autostart";  // Don't autostart playlist
    arguments << nativePath;  // The file to play
    
    // Start VLC detached with the file
    if (!QProcess::startDetached(m_vlcPath, arguments)) {
        QMessageBox::warning(this, "Error", 
            "Failed to launch VLC. Using default application instead.");
        openWithDefaultApp(filePath);
    }
}

void MainWindow::openWithDefaultApp(const QString& filePath) {
    if (!QDesktopServices::openUrl(QUrl::fromLocalFile(filePath))) {
        QMessageBox::warning(this, "Error", 
            "Failed to open file with default application:\n" + filePath);
    }
}

QString MainWindow::findVLCPath() {
    // Common VLC installation paths on Windows
    QStringList vlcPaths = {
        "C:/Program Files/VideoLAN/VLC/vlc.exe",
        "C:/Program Files (x86)/VideoLAN/VLC/vlc.exe",
        QDir::homePath() + "/AppData/Local/Programs/VLC/vlc.exe"
    };
    
    for (const QString& path : vlcPaths) {
        if (QFileInfo::exists(path)) {
            return path;
        }
    }
    
    // Try to find in PATH
    QString vlcInPath = "vlc.exe";
    QProcess process;
    process.start("where", QStringList() << vlcInPath);
    process.waitForFinished();
    QString output = process.readAllStandardOutput().trimmed();
    
    if (!output.isEmpty()) {
        return output.split('\n').first();
    }
    
    return QString(); // VLC not found
}

QString MainWindow::getFileTypeDescription(const QString& filePath) {
    QFileInfo fileInfo(filePath);
    QString ext = fileInfo.suffix().toLower();
    
    // Video formats
    if (QStringList{"mp4", "avi", "mkv", "mov", "wmv", "flv", "webm", "m4v", "mpg", "mpeg"}.contains(ext)) {
        return "Video";
    }
    // Audio formats
    if (QStringList{"mp3", "wav", "flac", "aac", "ogg", "wma", "m4a"}.contains(ext)) {
        return "Audio";
    }
    // Image formats
    if (QStringList{"jpg", "jpeg", "png", "gif", "bmp", "tiff", "tif", "webp", "svg", "ico", "raw", "cr2", "nef", "arw", "dng"}.contains(ext)) {
        return "Image";
    }
    // Document formats
    if (QStringList{"pdf", "doc", "docx", "txt", "rtf", "odt"}.contains(ext)) {
        return "Document";
    }
    if (QStringList{"xls", "xlsx", "ods", "csv"}.contains(ext)) {
        return "Spreadsheet";
    }
    if (QStringList{"ppt", "pptx", "odp"}.contains(ext)) {
        return "Presentation";
    }
    
    return "File";
}

void MainWindow::updateStatusBar(const QString& message) {
    m_statusLabel->setText(message);
    statusBar()->showMessage(message, 3000);
}
