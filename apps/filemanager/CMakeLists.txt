# freesbee-filemanager, shown as "Files". The QML and the folder model live in
# a static library (Freesbee.FileManager), as for the other apps, so the
# desktop preview can show the same view.

# libarchive is part of FreeBSD's base system (/usr/include/archive.h).
# Elsewhere, point LibArchive_INCLUDE_DIR and LibArchive_LIBRARY at a copy.
find_package(LibArchive)
if(NOT LibArchive_FOUND)
    message(FATAL_ERROR "freesbee-filemanager needs libarchive (archive.h and libarchive): "
                        "part of FreeBSD's base system; set LibArchive_INCLUDE_DIR and LibArchive_LIBRARY elsewhere")
endif()

qt_add_library(FreesbeeFileManager STATIC)

qt_add_qml_module(FreesbeeFileManager
    URI Freesbee.FileManager
    VERSION 1.0
    OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/qml/Freesbee/FileManager
    DEPENDENCIES TARGET FreesbeeUI
    QML_FILES
        FilesView.qml
        Main.qml
    SOURCES
        archiveops.h
        archiveops.cpp
        files.h
        files.cpp
        trashmodel.h
        trashmodel.cpp
)

target_include_directories(FreesbeeFileManager PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(FreesbeeFileManager PUBLIC Qt6::Quick FreesbeeUI::FreesbeeUI)
target_link_libraries(FreesbeeFileManager PRIVATE LibArchive::LibArchive)

add_library(FreesbeeFileManager_All INTERFACE)
target_link_libraries(FreesbeeFileManager_All INTERFACE
    FreesbeeFileManager FreesbeeFileManagerplugin FreesbeeFileManagerplugin_init)

qt_add_executable(freesbee-filemanager main.cpp)
target_link_libraries(freesbee-filemanager PRIVATE FreesbeeFileManager_All)

find_package(Qt6 QUIET COMPONENTS Test)
if(TARGET Qt6::Test)
    qt_add_executable(tst_filemanager_archives tests/tst_archives.cpp)
    target_link_libraries(tst_filemanager_archives PRIVATE FreesbeeFileManager Qt6::Test)
endif()

include(GNUInstallDirs)
install(TARGETS freesbee-filemanager RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES freesbee-filemanager.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES freesbee-filemanager.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
