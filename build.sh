#!/bin/bash

# Build script for Linux/macOS

set -e

echo "MediaOrganizer Build Script"
echo "==========================="
echo ""

# Check if CMake is installed
if ! command -v cmake &> /dev/null; then
    echo "✗ CMake not found. Please install CMake."
    exit 1
fi
echo "✓ CMake found: $(cmake --version | head -n1)"

# Check for Qt6
if [ -z "$CMAKE_PREFIX_PATH" ]; then
    echo "Warning: CMAKE_PREFIX_PATH not set. Trying to find Qt6..."
    
    # Try common locations
    if command -v qmake6 &> /dev/null; then
        QT_PATH=$(qmake6 -query QT_INSTALL_PREFIX)
        export CMAKE_PREFIX_PATH="$QT_PATH"
        echo "✓ Found Qt6 at: $QT_PATH"
    elif [ -d "/usr/lib/qt6" ]; then
        export CMAKE_PREFIX_PATH="/usr/lib/qt6"
        echo "✓ Found Qt6 at: /usr/lib/qt6"
    elif [ -d "$HOME/Qt/6.*/gcc_64" ]; then
        QT_PATH=$(ls -d $HOME/Qt/6.*/gcc_64 | head -n1)
        export CMAKE_PREFIX_PATH="$QT_PATH"
        echo "✓ Found Qt6 at: $QT_PATH"
    else
        echo "✗ Qt6 not found. Please install Qt6 or set CMAKE_PREFIX_PATH"
        exit 1
    fi
fi

echo ""
echo "Building MediaOrganizer..."
echo ""

# Clean previous build
if [ -d "build" ]; then
    echo "Cleaning previous build..."
    rm -rf build
fi

# Create build directory
mkdir build
cd build

# Configure with CMake
echo "Configuring project..."
cmake ..

# Build
echo ""
echo "Building project..."
CPU_COUNT=$(nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 4)
make -j$CPU_COUNT

cd ..

echo ""
echo "✓ Build completed successfully!"
echo ""
echo "Executable location: build/bin/MediaOrganizer"
echo ""
echo "To run the application:"
echo "  ./build/bin/MediaOrganizer"
echo ""

# Ask if user wants to run the application
read -p "Do you want to run the application now? (y/N) " -n 1 -r
echo
if [[ $REPLY =~ ^[Yy]$ ]]; then
    echo "Starting MediaOrganizer..."
    ./build/bin/MediaOrganizer
fi
