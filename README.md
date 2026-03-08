# MediaOrganizer

A powerful C++ desktop application for finding and managing duplicate media files and documents with content comparison capabilities.

## Features

- **Recursive Folder Scanning**: Automatically scans all subdirectories for media files and documents
- **Duplicate Detection**: Uses SHA-256 hash-based detection to identify potential duplicates
- **Content Verification**: Verifies if files with identical hashes actually have identical content
- **Difference Viewer**: Shows detailed differences between files (both text and binary files)
- **File Management**: 
  - Delete duplicate files (moves to recycle bin on Windows)
  - Merge duplicate files (keep one, delete others)
  - Batch operations on multiple files
- **Supported File Types**:
  - **Media**: MP4, AVI, MKV, MOV, WMV, FLV, MP3, WAV, FLAC, JPG, PNG, GIF, and more
  - **Documents**: PDF, DOC, DOCX, TXT, XLS, XLSX, PPT, PPTX, and more

## Screenshots

The application features:
- Tree view showing duplicate groups with file details
- Side-by-side file comparison
- Progress indicators for scanning and analysis
- Intuitive toolbar and menu system

## Requirements

### Build Requirements
- C++17 compatible compiler (GCC 7+, Clang 5+, MSVC 2017+, or Visual Studio 2026)
- CMake 3.16 or higher
- Qt6 (Core and Widgets modules)

### Runtime Requirements
- Qt6 runtime libraries
- Windows 7 or higher (for full recycle bin support)
- Linux or macOS (basic file operations supported)

## Building from Source

### Important Note
After building, the application requires Qt runtime DLLs to run. The Windows build script automatically deploys these. If you build manually, run:
```powershell
.\deploy.ps1
```

### Windows (Visual Studio)

1. **Install Qt6**:
   - Download and install Qt6 from [qt.io](https://www.qt.io/download)
   - Make sure to install the MSVC 2026, MSVC 2022, or MSVC 2019 kit

2. **Set Qt6 Path** (if not in PATH):
   ```powershell
   $env:CMAKE_PREFIX_PATH="C:\Qt\6.x.x\msvc2026_64"
   ```

3. **Build the project**:
   ```powershell
   mkdir build
   cd build
   cmake .. -G "Visual Studio 18 2026"
   cmake --build . --config Release
   ```

4. **Run the application**:
   ```powershell
   .\build\bin\Release\MediaOrganizer.exe
   ```

### Windows (MinGW)
**Quick Build** (Recommended):
```powershell
.\build.ps1
```
This will automatically build the project and deploy all required DLLs.

**Manual Build**:1. **Install Qt6 with MinGW**:
   - Download Qt6 with MinGW from [qt.io](https://www.qt.io/download)

2. **Build the project**:
   ```bash
   mkdir build
   cd build
   cmake .. -G "MinGW Makefiles"
   cmake --build . --config Release
   ```

### Linux

1. **Install dependencies**:
   ```bash
   # Ubuntu/Debian
   sudo apt install build-essential cmake qt6-base-dev

   # Fedora
   sudo dnf install gcc-c++ cmake qt6-qtbase-devel

   # Arch Linux
   sudo pacman -S base-devel cmake qt6-base
   ```

2. **Build the project**:
   ```bash
   mkdir build
   cd build
   cmake ..
   make -j$(nproc)
   ```

3. **Run the application**:
   ```bash
   ./build/bin/MediaOrganizer
   ```

### macOS

1. **Install dependencies**:
   ```bash
   brew install cmake qt@6
   ```

2. **Build the project**:
   ```bash
   mkdir build
   cd build
   cmake .. -DCMAKE_PREFIX_PATH=$(brew --prefix qt@6)
   make -j$(sysctl -n hw.ncpu)
   ```

3. **Run the application**:
   ```bash
   ./build/bin/MediaOrganizer
   ```

## Usage

1. **Select a Folder**: Click "Select Folder" button or use File → Select Folder
2. **Wait for Scan**: The application will recursively scan for media files and documents
3. **View Results**: Duplicate groups are displayed in a tree structure
   - Green = Files are identical
   - Red = Files have different content despite same size
4. **Compare Files**: Select two files and click "Compare Selected" to see differences
5. **Manage Duplicates**:
   - **Delete**: Select files and click "Delete Selected" (moves to recycle bin)
   - **Merge**: Select duplicate files and click "Merge Selected" (keeps first, deletes rest)

## Project Structure

```
MediaOrganizer/
├── CMakeLists.txt          # CMake build configuration
├── README.md               # This file
├── include/                # Header files
│   ├── MainWindow.h        # Main application window
│   ├── FileScanner.h       # Recursive file scanning
│   ├── DuplicateDetector.h # Duplicate detection logic
│   ├── ContentComparator.h # File content comparison
│   ├── FileManager.h       # File operations (delete/merge)
│   └── FileItem.h          # File metadata container
└── src/                    # Implementation files
    ├── main.cpp
    ├── MainWindow.cpp
    ├── FileScanner.cpp
    ├── DuplicateDetector.cpp
    ├── ContentComparator.cpp
    ├── FileManager.cpp
    └── FileItem.cpp
```

## Algorithm Details

### Duplicate Detection Process

1. **Size Grouping**: Files are first grouped by size (fast pre-filter)
2. **Hash Calculation**: For files with identical sizes, SHA-256 hashes are computed
   - For large files (>3MB), strategic sampling is used (first, middle, last 1MB)
   - For smaller files, complete hash is computed
3. **Content Verification**: Files with identical hashes are byte-compared to ensure true duplicates
4. **Difference Analysis**: For non-identical files, byte-level or line-level differences are identified

### Performance Optimization

- **Parallel Processing**: Ready-to-add threading support (currently single-threaded)
- **Smart Hashing**: Large file optimization reduces I/O operations
- **Progressive Updates**: UI updates every 100 files to maintain responsiveness
- **Memory Efficient**: Streaming file comparison for large files

## Troubleshooting

### Qt6 Not Found

If CMake cannot find Qt6, set the `CMAKE_PREFIX_PATH` environment variable:

```bash
# Windows
set CMAKE_PREFIX_PATH=C:\Qt\6.x.x\msvc2026_64

# Linux/macOS
export CMAKE_PREFIX_PATH=/path/to/Qt/6.x.x/gcc_64
```

### Build Errors

- Ensure you have C++17 support in your compiler
- Verify Qt6 installation (try `qmake6 --version`)
- Check CMake version (`cmake --version` should be 3.16+)

### Runtime Errors

- On Windows, ensure Qt6 DLLs are in PATH or next to the executable
- Use `windeployqt` (Windows) or `macdeployqt` (macOS) to bundle dependencies

## Future Enhancements

- [ ] Multi-threaded scanning and hashing
- [ ] Export duplicate report to CSV/PDF
- [ ] Smart duplicate resolution suggestions
- [ ] Image similarity detection (perceptual hashing)
- [ ] Audio/video duration and codec comparison
- [ ] Cloud storage integration
- [ ] Scheduled automatic scans

## License

This project is provided as-is for educational and personal use.

## Contributing

Contributions are welcome! Please feel free to submit pull requests or open issues for bugs and feature requests.

## Author

Created with C++ and Qt6

## Acknowledgments

- Qt Framework for the excellent GUI toolkit
- SHA-256 implementation from Qt's QCryptographicHash
