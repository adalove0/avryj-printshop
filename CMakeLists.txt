cmake_minimum_required(VERSION 3.21)

project(Printworks
    VERSION 0.1.0
    LANGUAGES CXX
)

# Compiler configuration

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

add_compile_definitions(QT_NO_KEYWORDS)

# Dependencies

find_package(Qt6 6.5 REQUIRED COMPONENTS
    Core
    Gui
    Widgets
    Svg
    PrintSupport
    Test
)

find_package(PkgConfig REQUIRED)
pkg_check_modules(GSF REQUIRED IMPORTED_TARGET libgsf-1)

# Core library

add_library(printworks_core STATIC
    # Public headers
    include/printworks/compoundfile.h
    include/printworks/pmwreader.h
    include/printworks/pmwarrayreader.h
    include/printworks/pmwscenereader.h
    include/printworks/pmwpreviewrenderer.h

    # Core utilities
    src/core/library.cpp
    src/core/compoundfile.cpp
    src/core/binaryreader.h

    # PMW format support
    src/formats/pmw/pmwreader.cpp
    src/formats/pmw/pmwarrayreader.cpp
    src/formats/pmw/pmwscenereader.cpp
    src/formats/pmw/pmwpreviewrenderer.cpp
    src/formats/pmw/pmwimage.h
)

target_include_directories(printworks_core PUBLIC
    ${PROJECT_SOURCE_DIR}/include
)

target_link_libraries(printworks_core
    PUBLIC
        Qt6::Core
        Qt6::Gui
    PRIVATE
        PkgConfig::GSF
)

# Export library

add_library(printworks_export INTERFACE)

target_link_libraries(printworks_export INTERFACE
    printworks_core
    Qt6::Svg
)

# Printing library

add_library(printworks_print INTERFACE)

target_link_libraries(printworks_print INTERFACE
    printworks_core
    Qt6::PrintSupport
)

# Desktop application

add_executable(printworks
    apps/desktop/main.cpp
    apps/desktop/previewwidget.h
)

target_link_libraries(printworks PRIVATE
    printworks_core
    printworks_export
    printworks_print
    Qt6::Widgets
)

# Command-line application

add_executable(printworks-cli
    apps/cli/main.cpp
)

target_link_libraries(printworks-cli PRIVATE
    printworks_core
)

# Testing

include(CTest)
