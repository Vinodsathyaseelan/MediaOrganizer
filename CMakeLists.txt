cmake_minimum_required(VERSION 3.16)
project(MediaOrganizer VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Find Qt5 components
find_package(Qt5 COMPONENTS Core Widgets REQUIRED)

# Include directories
include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# Source files
set(SOURCES
    src/main.cpp
    src/MainWindow.cpp
    src/FileScanner.cpp
    src/DuplicateDetector.cpp
    src/ContentComparator.cpp
    src/FileManager.cpp
    src/FileItem.cpp
)

# Header files
set(HEADERS
    include/MainWindow.h
    include/FileScanner.h
    include/DuplicateDetector.h
    include/ContentComparator.h
    include/FileManager.h
    include/FileItem.h
)

# Create executable
add_executable(${PROJECT_NAME} ${SOURCES} ${HEADERS})

# Link Qt libraries
target_link_libraries(${PROJECT_NAME} PRIVATE Qt5::Core Qt5::Widgets)

# Set output directories
set_target_properties(${PROJECT_NAME} PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)

# Windows specific settings
if(WIN32)
    set_target_properties(${PROJECT_NAME} PROPERTIES
        WIN32_EXECUTABLE ON
    )
endif()
