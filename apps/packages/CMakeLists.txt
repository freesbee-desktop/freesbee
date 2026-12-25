# freesbee-packages, shown as Packages: software from the FreeBSD repository.
# Reads the catalog with pkg as the user; installs and removes through the
# system helper (packages.* operations).

qt_add_library(FreesbeePackages STATIC)

qt_add_qml_module(FreesbeePackages
    URI Freesbee.Packages
    VERSION 1.0
    OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/qml/Freesbee/Packages
    DEPENDENCIES TARGET FreesbeeUI TARGET FreesbeeHelperQml
    QML_FILES
        Main.qml
        PackagesView.qml
        PackagePage.qml
        PackageIcon.qml
        PackageRow.qml
        AppCard.qml
        ConfirmSheet.qml
    SOURCES
        packagecatalog.h
        packagecatalog.cpp
        featured.h
        featured.cpp
)

target_include_directories(FreesbeePackages PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(FreesbeePackages PUBLIC Qt6::Quick FreesbeeUI::FreesbeeUI FreesbeeHelperQml_All)

add_library(FreesbeePackages_All INTERFACE)
target_link_libraries(FreesbeePackages_All INTERFACE
    FreesbeePackages FreesbeePackagesplugin FreesbeePackagesplugin_init)

qt_add_executable(freesbee-packages main.cpp)
target_link_libraries(freesbee-packages PRIVATE FreesbeePackages_All)

find_package(Qt6 QUIET COMPONENTS Test)
if(TARGET Qt6::Test)
    qt_add_executable(tst_packages tests/tst_packages.cpp)
    target_link_libraries(tst_packages PRIVATE FreesbeePackages_All Qt6::Test)
    target_compile_definitions(tst_packages PRIVATE
        FAKE_PKG="${CMAKE_CURRENT_SOURCE_DIR}/tests/fake-pkg")
endif()

include(GNUInstallDirs)
install(TARGETS freesbee-packages RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES freesbee-packages.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES freesbee-packages.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
