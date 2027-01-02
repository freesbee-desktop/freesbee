# Freesbee.Shell: the desktop's QML pieces (desktop, bars, app grid) as a
# static library, so freesbee-shell and the desktop preview share them.

qt_add_library(FreesbeeShell STATIC)

set_source_files_properties(Apps.qml ShellState.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

# The app icons the preview's app list shows (Apps.qml): Freesbee's own, from
# apps/, and the official apps from their repositories, copied into
# preview-icons/ (update them there when an app's icon changes).
set(_preview_icons)
foreach(_icon IN ITEMS
        calculator/freesbee-calculator filemanager/freesbee-filemanager
        help/freesbee-help packages/freesbee-packages
        screenshot/freesbee-screenshot settings/freesbee-settings
        text-editor/freesbee-text-editor)
    get_filename_component(_name ${_icon} NAME)
    set(_file ${PROJECT_SOURCE_DIR}/apps/${_icon}.svg)
    set_source_files_properties(${_file} PROPERTIES QT_RESOURCE_ALIAS preview-icons/${_name}.svg)
    list(APPEND _preview_icons ${_file})
endforeach()
list(APPEND _preview_icons
    preview-icons/freesbee-terminal.svg
    preview-icons/freesbee-weather.svg
    preview-icons/freesbee-monitor.svg
    # Stand-ins for the third-party apps (generic art, no project's mark).
    preview-icons/standin-browser.svg
    preview-icons/standin-mail.svg
    preview-icons/standin-code.svg
    preview-icons/standin-media.svg
    preview-icons/standin-image.svg)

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
        PlaceIcon.qml
        Desktop.qml
        BarShadows.qml
        TopPanel.qml
        BottomPanel.qml
        WorkspaceSwitcher.qml
        QuickToggle.qml
        QuickSettings.qml
        CalendarPanel.qml
        TopBar.qml
        TopBarPanel.qml
        TopMenus.qml
        BottomBar.qml
        NameWindow.qml
        SystemMenu.qml
        PowerDialog.qml
        NotificationBanners.qml
        NotificationCard.qml
        NotificationList.qml
        BatteryWarningCard.qml
        WorkspacePopup.qml
        TrayMenu.qml
        Reveal.qml
    RESOURCES
        ${_preview_icons}
        desktop-icons/document.svg
        desktop-icons/folder.svg
        desktop-icons/folder-place.svg
        desktop-icons/trash.svg
        desktop-icons/trash-full.svg
    SOURCES
        system.h
        system.cpp
        desktopentries.h
        desktopentries.cpp
        desktopfolder.h
        desktopfolder.cpp
        windows.h
        windows.cpp
        workspaces.h
        workspaces.cpp
        shellmenus.h
        shellmenus.cpp
        shellapps.h
        shellapps.cpp
        idle.h
        idle.cpp
        updatechecker.h
        updatechecker.cpp
        notifications.h
        notifications.cpp
        tray.h
        tray.cpp
        mediaplayers.h
        mediaplayers.cpp
        sounds.h
        sounds.cpp
        devicesounds.h
        devicesounds.cpp
        shellsounds.h
        shellsounds.cpp
)

target_link_libraries(FreesbeeShell PUBLIC Qt6::Gui Qt6::Quick FreesbeeUI::FreesbeeUI
    FreesbeeHelperClient FreesbeePower FreesbeeSound)
target_compile_definitions(FreesbeeShell PRIVATE FREESBEE_VERSION="${PROJECT_VERSION}")

# Windows and workspaces come from the compositor over Wayland protocols
# (protocols/, copied from wlr-protocols and wayland-protocols), and so do
# idle times and turning screens off (Idle). Without Qt's
# Wayland client the lists stay empty, as in the desktop preview.
if(Qt6WaylandClient_FOUND)
    enable_language(C)  # wayland-scanner writes the protocol code in C
    qt6_generate_wayland_protocol_client_sources(FreesbeeShell FILES
        ${CMAKE_CURRENT_SOURCE_DIR}/protocols/wlr-foreign-toplevel-management-unstable-v1.xml
        ${CMAKE_CURRENT_SOURCE_DIR}/protocols/ext-workspace-v1.xml
        ${CMAKE_CURRENT_SOURCE_DIR}/protocols/ext-idle-notify-v1.xml
        ${CMAKE_CURRENT_SOURCE_DIR}/protocols/wlr-output-power-management-unstable-v1.xml)
    target_link_libraries(FreesbeeShell PUBLIC Qt6::WaylandClient)
    target_compile_definitions(FreesbeeShell PRIVATE FREESBEE_HAVE_WAYLAND)
else()
    message(STATUS "freesbee: Qt Wayland client NOT found, the shell will not see windows or workspaces")
endif()

# App menus in the top bar (ShellMenus), tray icons (Tray) and media players
# (MediaPlayers) arrive over D-Bus.
if(Qt6DBus_FOUND)
    target_link_libraries(FreesbeeShell PUBLIC Qt6::DBus)
    target_compile_definitions(FreesbeeShell PRIVATE FREESBEE_HAVE_DBUS)
endif()

add_library(FreesbeeShell_All INTERFACE)
target_link_libraries(FreesbeeShell_All INTERFACE FreesbeeShell FreesbeeShellplugin FreesbeeShellplugin_init)

find_package(Qt6 QUIET COMPONENTS Test)
if(TARGET Qt6::Test)
    qt_add_executable(tst_shell_system tests/tst_system.cpp)
    target_include_directories(tst_shell_system PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(tst_shell_system PRIVATE FreesbeeShell Qt6::Test)
    qt_add_executable(tst_shellsounds tests/tst_shellsounds.cpp)
    target_include_directories(tst_shellsounds PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(tst_shellsounds PRIVATE FreesbeeShell Qt6::Test)
    qt_add_executable(tst_devicesounds tests/tst_devicesounds.cpp)
    target_include_directories(tst_devicesounds PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(tst_devicesounds PRIVATE FreesbeeShell Qt6::Test)
    qt_add_executable(tst_topmenus tests/tst_topmenus.cpp)
    target_link_libraries(tst_topmenus PRIVATE FreesbeeShell_All Qt6::Quick Qt6::Test)
    qt_add_executable(tst_reveal tests/tst_reveal.cpp)
    target_link_libraries(tst_reveal PRIVATE FreesbeeShell_All Qt6::Quick Qt6::Test)
    qt_add_executable(tst_notifications tests/tst_notifications.cpp)
    target_include_directories(tst_notifications PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(tst_notifications PRIVATE FreesbeeShell Qt6::Test)
    if(Qt6DBus_FOUND)
        qt_add_executable(tst_tray tests/tst_tray.cpp)
        target_include_directories(tst_tray PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
        target_compile_definitions(tst_tray PRIVATE FREESBEE_HAVE_DBUS)
        target_link_libraries(tst_tray PRIVATE FreesbeeShell Qt6::Test)
        qt_add_executable(tst_mediaplayers tests/tst_mediaplayers.cpp)
        target_include_directories(tst_mediaplayers PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
        target_compile_definitions(tst_mediaplayers PRIVATE FREESBEE_HAVE_DBUS)
        target_link_libraries(tst_mediaplayers PRIVATE FreesbeeShell Qt6::Test)
    endif()
endif()

# ---------------------------------------------------------------- freesbee-shell
qt_add_executable(freesbee-shell main.cpp)
target_link_libraries(freesbee-shell PRIVATE FreesbeeShell_All FreesbeeLabwcConfig FreesbeeDisplays)

if(LayerShellQt_FOUND)
    target_link_libraries(freesbee-shell PRIVATE LayerShellQt::Interface)
    target_compile_definitions(freesbee-shell PRIVATE FREESBEE_HAVE_LAYERSHELL)
endif()

include(GNUInstallDirs)
install(TARGETS freesbee-shell RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
