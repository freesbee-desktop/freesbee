# Freesbee.Shell: the desktop's QML pieces (desktop, bars, app grid) as a
# static library, so freesbee-shell and the desktop preview share them.

qt_add_library(FreesbeeShell STATIC)

set_source_files_properties(Apps.qml ShellState.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(FreesbeeShell
    URI Freesbee.Shell
    VERSION 1.0
    OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/qml/Freesbee/Shell
    DEPENDENCIES TARGET FreesbeeUI
    QML_FILES
        Apps.qml
        ShellState.qml
        AppGridWindow.qml
        AppIcon.qml
        AppGrid.qml
        DesktopIcon.qml
        DesktopIcons.qml
        Desktop.qml
        TopPanel.qml
        BottomPanel.qml
        WorkspaceSwitcher.qml
        Wallpaper.qml
        Tagline.qml
        QuickToggle.qml
        QuickSettings.qml
        TopBar.qml
        BottomBar.qml
    SOURCES
        system.h
        system.cpp
        desktopentries.h
        desktopentries.cpp
)

target_link_libraries(FreesbeeShell PUBLIC Qt6::Gui Qt6::Quick FreesbeeUI::FreesbeeUI)

add_library(FreesbeeShell_All INTERFACE)
target_link_libraries(FreesbeeShell_All INTERFACE FreesbeeShell FreesbeeShellplugin FreesbeeShellplugin_init)

# ---------------------------------------------------------------- freesbee-shell
qt_add_executable(freesbee-shell main.cpp)
target_link_libraries(freesbee-shell PRIVATE FreesbeeShell_All)

if(LayerShellQt_FOUND)
    target_link_libraries(freesbee-shell PRIVATE LayerShellQt::Interface)
    target_compile_definitions(freesbee-shell PRIVATE FREESBEE_HAVE_LAYERSHELL)
endif()

include(GNUInstallDirs)
install(TARGETS freesbee-shell RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
