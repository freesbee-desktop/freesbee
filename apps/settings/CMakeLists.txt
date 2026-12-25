# freesbee-settings, shown as "Settings". The QML and its C++ helpers live in
# a static library (Freesbee.Settings), as for the other apps.

qt_add_library(FreesbeeSettingsApp STATIC)

qt_add_qml_module(FreesbeeSettingsApp
    URI Freesbee.Settings
    VERSION 1.0
    OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/qml/Freesbee/Settings
    DEPENDENCIES TARGET FreesbeeUI
    QML_FILES
        Main.qml
        SettingsView.qml
        SettingsPage.qml
        SettingsGroup.qml
        SettingRow.qml
        SettingToggle.qml
        ChoiceRow.qml
        DisplaysPage.qml
        WallpaperView.qml
        AppearancePage.qml
        WallpaperPage.qml
        DesktopPage.qml
        AboutPage.qml
        DefaultAppsPage.qml
        KeyboardPage.qml
        LayoutPicker.qml
        PointerPage.qml
        DateTimePage.qml
        ZonePicker.qml
        AuthSheet.qml
        WifiPage.qml
        NetworkRow.qml
        JoinSheet.qml
        RenameSheet.qml
    SOURCES
        system.h
        system.cpp
        defaultapps.h
        defaultapps.cpp
        keyboardlayouts.h
        keyboardlayouts.cpp
        displaysforeign.h
        systemhelper.h
        systemhelper.cpp
        datetime.h
        datetime.cpp
)

target_compile_definitions(FreesbeeSettingsApp PRIVATE FREESBEE_VERSION="${PROJECT_VERSION}")
find_package(Qt6 REQUIRED COMPONENTS Network)
target_link_libraries(FreesbeeSettingsApp PUBLIC Qt6::Quick Qt6::Network FreesbeeUI::FreesbeeUI FreesbeeDisplays)

add_library(FreesbeeSettingsApp_All INTERFACE)
target_link_libraries(FreesbeeSettingsApp_All INTERFACE
    FreesbeeSettingsApp FreesbeeSettingsAppplugin FreesbeeSettingsAppplugin_init)

qt_add_executable(freesbee-settings main.cpp)
target_link_libraries(freesbee-settings PRIVATE FreesbeeSettingsApp_All)

include(GNUInstallDirs)
install(TARGETS freesbee-settings RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES freesbee-settings.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES freesbee-settings.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
