cmake_minimum_required(VERSION 3.21)

project(avryj-printshop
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

add_library(avryj_printshop_core STATIC
    # Public headers
    include/avryj-printshop/compoundfile.h
    include/avryj-printshop/pmwreader.h
    include/avryj-printshop/pmwarrayreader.h
    include/avryj-printshop/pmwscenereader.h
    include/avryj-printshop/pmwpreviewrenderer.h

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
    src/formats/pmw/pmwwmf.h
    src/formats/pmw/pmwpath.h
    src/formats/pmw/pmwdecode_p.h
    src/formats/pmw/pmwtext.cpp
    src/formats/pmw/pmwgraphics.cpp
    src/formats/pmw/pmwrender_p.h
    src/formats/pmw/pmwwarp_p.h
    src/formats/pmw/pmwtextrenderer.cpp
    src/formats/pmw/pmwgraphicrenderer.cpp
)

target_include_directories(avryj_printshop_core PUBLIC
    ${PROJECT_SOURCE_DIR}/include
)

target_link_libraries(avryj_printshop_core
    PUBLIC
        Qt6::Core
        Qt6::Gui
    PRIVATE
        PkgConfig::GSF
)

# Export library

add_library(avryj_printshop_export STATIC
    include/avryj-printshop/output.h
    src/export/output.cpp
    include/avryj-printshop/artwork.h
    src/export/artwork.cpp
)

target_link_libraries(avryj_printshop_export PUBLIC
    avryj_printshop_core
    Qt6::Svg
)

# Printing library

add_library(avryj_printshop_print STATIC
    src/printing/printer.cpp
    src/printing/printlayout.cpp
    src/printing/sheet.cpp
    src/lenticular/pitchtest.cpp
    include/avryj-printshop/pitchtest.h
    include/avryj-printshop/sheet.h
    include/avryj-printshop/printlayout.h
)

target_link_libraries(avryj_printshop_print PUBLIC
    avryj_printshop_export
    Qt6::PrintSupport
)

# Desktop application

qt_add_executable(avryj-printshop
    apps/desktop/main.cpp
    apps/desktop/previewwidget.h
    apps/desktop/updatecheck.h
    apps/desktop/precisionprint.h
    apps/desktop/printersetup.h
    apps/desktop/printerprofiles.h
    apps/desktop/profiledialog.h
    apps/desktop/workflowdialogs.h
    apps/desktop/sheetdialog.h
    apps/desktop/diagnosticlog.h
    apps/desktop/pitchdialog.h
)

set_target_properties(avryj-printshop PROPERTIES WIN32_EXECUTABLE TRUE)

target_link_libraries(avryj-printshop PRIVATE
    avryj_printshop_core
    avryj_printshop_export
    avryj_printshop_print
    Qt6::Widgets
)

if(WIN32)
    target_link_libraries(avryj-printshop PRIVATE user32)
endif()

# Command-line application

add_executable(avryj-printshop-cli
    apps/cli/main.cpp
)

target_link_libraries(avryj-printshop-cli PRIVATE
    avryj_printshop_export
)

# Testing

include(CTest)
if(BUILD_TESTING)
    add_executable(avryj-printshop-output-test tests/unit/outputtest.cpp)
    target_link_libraries(avryj-printshop-output-test PRIVATE avryj_printshop_print)
    add_executable(avryj-printshop-workflow-test tests/unit/workflowtest.cpp)
    target_link_libraries(avryj-printshop-workflow-test PRIVATE avryj_printshop_print)
    add_executable(avryj-printshop-desktop-workflow-test tests/unit/desktopworkflowtest.cpp)
    target_link_libraries(avryj-printshop-desktop-workflow-test PRIVATE avryj_printshop_print Qt6::Widgets)
    add_executable(avryj-printshop-update-offer-test tests/unit/updateoffertest.cpp)
    target_link_libraries(avryj-printshop-update-offer-test PRIVATE Qt6::Widgets Qt6::Test)
    if(WIN32)
        target_link_libraries(avryj-printshop-update-offer-test PRIVATE user32)
    endif()
    add_test(NAME update-offer COMMAND avryj-printshop-update-offer-test)
    set_tests_properties(update-offer PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 30)
    add_executable(avryj-printshop-pitch-test tests/unit/pitchtest.cpp)
    target_link_libraries(avryj-printshop-pitch-test PRIVATE avryj_printshop_print)
    add_test(NAME lenticular-pitch COMMAND avryj-printshop-pitch-test)
    set_tests_properties(lenticular-pitch PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 60)
    add_test(NAME desktop-workflow COMMAND avryj-printshop-desktop-workflow-test ${PROJECT_SOURCE_DIR}/tests/fixtures/pri1/abc_italic_b.sig)
    set_tests_properties(desktop-workflow PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 90)
    add_test(NAME artwork-workflow COMMAND avryj-printshop-workflow-test)
    set_tests_properties(artwork-workflow PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
    add_test(NAME output-geometry COMMAND avryj-printshop-output-test)
    add_test(NAME pmw-corpus COMMAND avryj-printshop-output-test ${PROJECT_SOURCE_DIR}/tests/fixtures)
    set_tests_properties(output-geometry pmw-corpus PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
    set_tests_properties(pmw-corpus PROPERTIES SKIP_RETURN_CODE 77)
endif()
