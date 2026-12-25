# freesbee-help: the user documentation (docs/user/<language>, installed to
# share/freesbee/help/<language>) in a native viewer. The QML lives in a static
# library (Freesbee.Help), as with the other apps.

qt_add_library(FreesbeeHelp STATIC)

qt_add_qml_module(FreesbeeHelp
    URI Freesbee.Help
    VERSION 1.0
    OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/qml/Freesbee/Help
    DEPENDENCIES TARGET FreesbeeUI
    QML_FILES
        HelpView.qml
        Main.qml
    SOURCES
        helplibrary.h
        helplibrary.cpp
)

target_include_directories(FreesbeeHelp PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(FreesbeeHelp PUBLIC Qt6::Quick FreesbeeUI::FreesbeeUI)
# Run from the build tree, it finds the pages in the sources.
target_compile_definitions(FreesbeeHelp PRIVATE
    FREESBEE_HELP_SOURCE_ROOT="${PROJECT_SOURCE_DIR}/docs/user")

add_library(FreesbeeHelp_All INTERFACE)
target_link_libraries(FreesbeeHelp_All INTERFACE
    FreesbeeHelp FreesbeeHelpplugin FreesbeeHelpplugin_init)

qt_add_executable(freesbee-help main.cpp)
target_link_libraries(freesbee-help PRIVATE FreesbeeHelp_All)

find_package(Qt6 QUIET COMPONENTS Test)
if(TARGET Qt6::Test)
    qt_add_executable(tst_help tests/tst_help.cpp)
    target_link_libraries(tst_help PRIVATE FreesbeeHelp Qt6::Test)
endif()

include(GNUInstallDirs)
install(TARGETS freesbee-help RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES freesbee-help.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES freesbee-help.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
# docs/user/<language>/ → share/freesbee/help/<language>/
install(DIRECTORY ${PROJECT_SOURCE_DIR}/docs/user/
        DESTINATION ${CMAKE_INSTALL_DATADIR}/freesbee/help)
