# freesbee-filemanager, shown as "Files". The QML and the folder model live in
# a static library (Freesbee.FileManager), as for the other apps, so the
# desktop preview can show the same view.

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
        foldermodel.h
        foldermodel.cpp
        files.h
        files.cpp
        trashmodel.h
        trashmodel.cpp
)

target_link_libraries(FreesbeeFileManager PUBLIC Qt6::Quick FreesbeeUI::FreesbeeUI)

add_library(FreesbeeFileManager_All INTERFACE)
target_link_libraries(FreesbeeFileManager_All INTERFACE
    FreesbeeFileManager FreesbeeFileManagerplugin FreesbeeFileManagerplugin_init)

qt_add_executable(freesbee-filemanager main.cpp)
target_link_libraries(freesbee-filemanager PRIVATE FreesbeeFileManager_All)

include(GNUInstallDirs)
install(TARGETS freesbee-filemanager RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES freesbee-filemanager.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES freesbee-filemanager.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
