# freesbee-settings, shown as "Settings". The QML and its C++ helpers live in
# a static library (Freesbee.Settings), as for the other apps.

qt_add_library(FreesbeeSettingsApp STATIC)

qt_add_qml_module(FreesbeeSettingsApp
    URI Freesbee.Settings
    VERSION 1.0
    OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/qml/Freesbee/Settings
    DEPENDENCIES TARGET FreesbeeUI TARGET FreesbeeHelperQml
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
        LanguagePage.qml
        LayoutPicker.qml
        PointerPage.qml
        DateTimePage.qml
        ZonePicker.qml
        WifiPage.qml
        NetworkRow.qml
        JoinSheet.qml
        RenameSheet.qml
        EnergyPage.qml
        UpdatesPage.qml
        FreeBSDPage.qml
    SOURCES
        system.h
        system.cpp
        defaultapps.h
        defaultapps.cpp
        keyboardlayouts.h
        keyboardlayouts.cpp
        displaysforeign.h
        datetime.h
        datetime.cpp
        energy.h
        energy.cpp
)

target_compile_definitions(FreesbeeSettingsApp PRIVATE FREESBEE_VERSION="${PROJECT_VERSION}"
    FREESBEE_HOMEPAGE="${PROJECT_HOMEPAGE_URL}")
target_link_libraries(FreesbeeSettingsApp PUBLIC Qt6::Quick FreesbeeUI::FreesbeeUI FreesbeeDisplays
    FreesbeeHelperClient FreesbeeHelperQml_All FreesbeePower)

add_library(FreesbeeSettingsApp_All INTERFACE)
target_link_libraries(FreesbeeSettingsApp_All INTERFACE
    FreesbeeSettingsApp FreesbeeSettingsAppplugin FreesbeeSettingsAppplugin_init)

qt_add_executable(freesbee-settings main.cpp)
target_link_libraries(freesbee-settings PRIVATE FreesbeeSettingsApp_All)

include(GNUInstallDirs)
install(TARGETS freesbee-settings RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES freesbee-settings.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES freesbee-settings.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
