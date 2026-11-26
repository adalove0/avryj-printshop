
cmake_minimum_required(VERSION 3.21)

project(Printworks
    VERSION 0.1.0
    LANGUAGES CXX
)

# compiler configuration

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

add_compile_definitions(QT_NO_KEYWORDS)

# dependencies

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

# core library

add_library(printworks_core STATIC
    include/printworks/compoundfile.h
    include/printworks/pmwreader.h

    src/core/library.cpp
    src/core/compoundfile.cpp
    src/core/binaryreader.h

    src/formats/pmw/pmwreader.cpp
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

# export library

add_library(printworks_export INTERFACE)

target_link_libraries(printworks_export INTERFACE
    printworks_core
    Qt6::Svg
)

# printing library

add_library(printworks_print INTERFACE)

target_link_libraries(printworks_print INTERFACE
    printworks_core
    Qt6::PrintSupport
)

# desktop application

add_executable(printworks
    apps/desktop/main.cpp
)

target_link_libraries(printworks PRIVATE
    printworks_core
    printworks_export
    printworks_print
    Qt6::Widgets
)

# command-line application

add_executable(printworks-cli
    apps/cli/main.cpp
)

target_link_libraries(printworks-cli PRIVATE
    printworks_core
)

# testing

include(CTest)
