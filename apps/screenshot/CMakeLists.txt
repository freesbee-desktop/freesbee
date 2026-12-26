# freesbee-screenshot: screenshots of the screens, a region or a window, over
# Wayland protocols labwc offers (protocols/, copied from wayland-protocols):
# ext-image-copy-capture-v1 with ext-image-capture-source-v1, the window list
# (ext-foreign-toplevel-list-v1) and the clipboard (ext-data-control-v1).
#
# The capture talks to the compositor over a connection of its own, in plain
# libwayland (capture.cpp), so it needs wayland-client and wayland-scanner
# (graphics/wayland on FreeBSD) but not Qt's Wayland module. LayerShellQt,
# when found, keeps the toolbar and the selection above everything.

# pkg-config only gives hints: the header and library are looked up directly
# and wrapped in a target of our own, so a build tree configured before
# (with pkg-config's results cached) finds them the same way.
find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
    pkg_check_modules(_FREESBEE_WL QUIET wayland-client)
    pkg_get_variable(_freesbee_wayland_scanner wayland-scanner wayland_scanner)
endif()
find_path(WAYLAND_CLIENT_INCLUDE_DIR wayland-client.h HINTS ${_FREESBEE_WL_INCLUDE_DIRS})
find_library(WAYLAND_CLIENT_LIBRARY NAMES wayland-client HINTS ${_FREESBEE_WL_LIBRARY_DIRS})
if(_freesbee_wayland_scanner AND EXISTS "${_freesbee_wayland_scanner}")
    set(WAYLAND_SCANNER "${_freesbee_wayland_scanner}" CACHE FILEPATH "wayland-scanner")
else()
    find_program(WAYLAND_SCANNER NAMES wayland-scanner)
endif()
if(NOT WAYLAND_CLIENT_INCLUDE_DIR OR NOT WAYLAND_CLIENT_LIBRARY OR NOT WAYLAND_SCANNER)
    message(STATUS "freesbee: wayland-client or wayland-scanner NOT found, freesbee-screenshot is not built")
    return()
endif()
if(NOT TARGET Freesbee::WaylandClient)
    add_library(Freesbee::WaylandClient INTERFACE IMPORTED)
    set_target_properties(Freesbee::WaylandClient PROPERTIES
        INTERFACE_INCLUDE_DIRECTORIES "${WAYLAND_CLIENT_INCLUDE_DIR}"
        INTERFACE_LINK_LIBRARIES "${WAYLAND_CLIENT_LIBRARY}")
endif()

enable_language(C)   # the protocol code wayland-scanner writes

set(_protocol_sources)
foreach(protocol IN ITEMS ext-image-capture-source-v1 ext-image-copy-capture-v1
                          ext-foreign-toplevel-list-v1 ext-data-control-v1)
    set(xml ${CMAKE_CURRENT_SOURCE_DIR}/protocols/${protocol}.xml)
    set(header ${CMAKE_CURRENT_BINARY_DIR}/${protocol}-client-protocol.h)
    set(code ${CMAKE_CURRENT_BINARY_DIR}/${protocol}-protocol.c)
    add_custom_command(OUTPUT ${header}
        COMMAND ${WAYLAND_SCANNER} client-header ${xml} ${header}
        DEPENDS ${xml} VERBATIM)
    add_custom_command(OUTPUT ${code}
        COMMAND ${WAYLAND_SCANNER} private-code ${xml} ${code}
        DEPENDS ${xml} VERBATIM)
    list(APPEND _protocol_sources ${header} ${code})
endforeach()

add_library(FreesbeeCapture STATIC capture.h capture.cpp ${_protocol_sources})
target_include_directories(FreesbeeCapture PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_BINARY_DIR})
target_link_libraries(FreesbeeCapture PUBLIC Qt6::Gui Freesbee::WaylandClient)

qt_add_library(FreesbeeScreenshot STATIC)

qt_add_qml_module(FreesbeeScreenshot
    URI Freesbee.Screenshot
    VERSION 1.0
    OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/qml/Freesbee/Screenshot
    DEPENDENCIES TARGET FreesbeeUI
    QML_FILES
        Main.qml
        Toolbar.qml
        SelectionOverlay.qml
        WindowPicker.qml
    SOURCES
        shooter.h
        shooter.cpp
)

target_link_libraries(FreesbeeScreenshot PUBLIC Qt6::Quick FreesbeeUI::FreesbeeUI FreesbeeCapture)

find_package(Qt6 QUIET COMPONENTS DBus)
if(TARGET Qt6::DBus)
    target_link_libraries(FreesbeeScreenshot PUBLIC Qt6::DBus)
    target_compile_definitions(FreesbeeScreenshot PRIVATE FREESBEE_HAVE_DBUS)
endif()

find_package(LayerShellQt QUIET)
if(LayerShellQt_FOUND)
    target_link_libraries(FreesbeeScreenshot PUBLIC LayerShellQt::Interface)
    target_compile_definitions(FreesbeeScreenshot PRIVATE FREESBEE_HAVE_LAYERSHELL)
endif()

add_library(FreesbeeScreenshot_All INTERFACE)
target_link_libraries(FreesbeeScreenshot_All INTERFACE
    FreesbeeScreenshot FreesbeeScreenshotplugin FreesbeeScreenshotplugin_init)

qt_add_executable(freesbee-screenshot main.cpp)
target_link_libraries(freesbee-screenshot PRIVATE FreesbeeScreenshot_All)

include(GNUInstallDirs)
install(TARGETS freesbee-screenshot RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES freesbee-screenshot.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES freesbee-screenshot.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
