# The freesbee session: freesbee-session (starts labwc with freesbee's
# configuration), its entry for display managers, the labwc configuration and
# the labwc theme.

include(GNUInstallDirs)

set(FREESBEE_LABWC_CONFIG_DIR "${CMAKE_INSTALL_FULL_DATADIR}/freesbee/labwc")

configure_file(freesbee-session.in freesbee-session @ONLY)
configure_file(freesbee.desktop.in freesbee.desktop @ONLY)

install(PROGRAMS ${CMAKE_CURRENT_BINARY_DIR}/freesbee-session
    DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/freesbee.desktop
    DESTINATION ${CMAKE_INSTALL_DATADIR}/wayland-sessions)

set(_labwc ${PROJECT_SOURCE_DIR}/config/labwc)
install(FILES ${_labwc}/rc.xml ${_labwc}/menu.xml
    DESTINATION ${CMAKE_INSTALL_DATADIR}/freesbee/labwc)
install(PROGRAMS ${_labwc}/autostart
    DESTINATION ${CMAKE_INSTALL_DATADIR}/freesbee/labwc)
# labwc finds the theme by the name in rc.xml (<theme><name>freesbee</name>)
# under $XDG_DATA_DIRS/themes, which freesbee-session points at this prefix.
install(FILES ${PROJECT_SOURCE_DIR}/config/labwc-theme/themerc
    DESTINATION ${CMAKE_INSTALL_DATADIR}/themes/freesbee/labwc)
