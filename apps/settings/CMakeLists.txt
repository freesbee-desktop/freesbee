# freesbee-settings, shown as "Settings". The QML and its C++ helpers live in
# a static library (Freesbee.Settings), as for the other apps.

qt_add_library(FreesbeeSettingsApp STATIC)

# Installs: one for the app, outliving the Updates page.
set_source_files_properties(Installs.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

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
        NetworkPage.qml
        NetworkRow.qml
        JoinSheet.qml
        RenameSheet.qml
        EnergyPage.qml
        SoundPage.qml
        UpdatesPage.qml
        Installs.qml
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
        soundsettings.h
        soundsettings.cpp
        network.h
        network.cpp
)

target_compile_definitions(FreesbeeSettingsApp PRIVATE FREESBEE_VERSION="${PROJECT_VERSION}"
    FREESBEE_HOMEPAGE="${PROJECT_HOMEPAGE_URL}")
target_link_libraries(FreesbeeSettingsApp PUBLIC Qt6::Quick FreesbeeUI::FreesbeeUI FreesbeeDisplays
    FreesbeeHelperClient FreesbeeHelperQml_All FreesbeePower FreesbeeSound)

# Notifications (SettingsSystem.notify), over D-Bus when Qt has it.
if(TARGET Qt6::DBus)
    target_link_libraries(FreesbeeSettingsApp PRIVATE Qt6::DBus)
    target_compile_definitions(FreesbeeSettingsApp PRIVATE FREESBEE_HAVE_DBUS)
endif()

add_library(FreesbeeSettingsApp_All INTERFACE)
target_link_libraries(FreesbeeSettingsApp_All INTERFACE
    FreesbeeSettingsApp FreesbeeSettingsAppplugin FreesbeeSettingsAppplugin_init)

qt_add_executable(freesbee-settings main.cpp)
target_link_libraries(freesbee-settings PRIVATE FreesbeeSettingsApp_All)

find_package(Qt6 QUIET COMPONENTS Test)
if(TARGET Qt6::Test)
    # The Network page's parsers, against tests/network-sample (also the
    # smoke test's sample).
    qt_add_executable(tst_settings_network tests/tst_network.cpp network.cpp)
    target_include_directories(tst_settings_network PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_compile_definitions(tst_settings_network PRIVATE
        NETWORK_SAMPLE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/network-sample")
    target_link_libraries(tst_settings_network PRIVATE Qt6::Qml Qt6::Test)
    # The Sound page clicked: Test's Play starts the player (needs a mixer).
    qt_add_executable(tst_settings_sound tests/tst_sound.cpp)
    target_link_libraries(tst_settings_sound PRIVATE FreesbeeSettingsApp_All Qt6::Test)
    # Closed during an update: hidden until the install ends, then quits.
    qt_add_executable(tst_settings_installs tests/tst_installs.cpp)
    target_link_libraries(tst_settings_installs PRIVATE FreesbeeSettingsApp_All Qt6::Test)
endif()

include(GNUInstallDirs)
install(TARGETS freesbee-settings RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES freesbee-settings.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES freesbee-settings.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
