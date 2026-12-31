# freesbee-lock: the lock screen, over ext-session-lock-v1 (the protocol file
# is copied from wayland-protocols). It needs Qt's Wayland client, with its
# private headers (a lock surface is a Qt shell integration, as layer-shell-qt
# does for layer surfaces), and PAM for the password.
#
# LockScreen.qml is in a static QML module (Freesbee.Lock), as for the apps,
# so the desktop preview can show it.

qt_add_library(FreesbeeLock STATIC)

qt_add_qml_module(FreesbeeLock
    URI Freesbee.Lock
    VERSION 1.0
    OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/qml/Freesbee/Lock
    DEPENDENCIES TARGET FreesbeeUI
    QML_FILES
        LockScreen.qml
    SOURCES
        authenticator.h
        authenticator.cpp
        powerstatus.h
        powerstatus.cpp
        capslock.h
        capslock.cpp
)

find_path(PAM_INCLUDE_DIR security/pam_appl.h)
find_library(PAM_LIBRARY pam)
if(NOT PAM_INCLUDE_DIR OR NOT PAM_LIBRARY)
    message(FATAL_ERROR "freesbee-lock needs PAM (security/pam_appl.h and libpam): "
                        "part of FreeBSD's base system; set PAM_INCLUDE_DIR and PAM_LIBRARY elsewhere")
endif()
target_include_directories(FreesbeeLock PRIVATE ${PAM_INCLUDE_DIR})
target_link_libraries(FreesbeeLock PUBLIC Qt6::Quick FreesbeeUI::FreesbeeUI FreesbeePower ${PAM_LIBRARY})

add_library(FreesbeeLock_All INTERFACE)
target_link_libraries(FreesbeeLock_All INTERFACE FreesbeeLock FreesbeeLockplugin FreesbeeLockplugin_init)

find_package(Qt6 QUIET COMPONENTS Test)
if(TARGET Qt6::Test)
    # Caps Lock from key events, on Wayland and elsewhere.
    qt_add_executable(tst_capslock tests/tst_capslock.cpp capslock.cpp)
    target_include_directories(tst_capslock PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(tst_capslock PRIVATE Qt6::Gui Qt6::Qml Qt6::Test)
endif()

# Qt 6.10 and later ask for private modules by name (and warn that their API
# may change between Qt versions: known, as for layer-shell-qt).
if(Qt6WaylandClient_FOUND)
    set(QT_NO_PRIVATE_MODULE_WARNING ON)
    find_package(Qt6 QUIET COMPONENTS WaylandClientPrivate)
endif()
if(Qt6WaylandClient_FOUND AND TARGET Qt6::WaylandClientPrivate)
    enable_language(C)
    # The protocol and the lock surfaces, apart so tests can use them too.
    add_library(FreesbeeSessionLock STATIC sessionlock.h sessionlock.cpp)
    qt6_generate_wayland_protocol_client_sources(FreesbeeSessionLock FILES
        ${CMAKE_CURRENT_SOURCE_DIR}/ext-session-lock-v1.xml)
    target_include_directories(FreesbeeSessionLock PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_BINARY_DIR})
    target_link_libraries(FreesbeeSessionLock PUBLIC Qt6::Gui Qt6::WaylandClient Qt6::WaylandClientPrivate)

    qt_add_executable(freesbee-lock main.cpp)
    target_link_libraries(freesbee-lock PRIVATE FreesbeeLock_All FreesbeeSessionLock)

    include(GNUInstallDirs)
    install(TARGETS freesbee-lock RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
    # PAM service: OpenPAM reads /usr/local/etc/pam.d as well as /etc/pam.d.
    install(FILES pam/freesbee-lock DESTINATION ${CMAKE_INSTALL_SYSCONFDIR}/pam.d)
else()
    message(STATUS "freesbee: Qt Wayland client (with private headers) not found, freesbee-lock is not built")
endif()
