# The freesbee session: freesbee-session (starts labwc with freesbee's
# configuration), freesbee-open-terminal, its entry for display managers, the labwc
# configuration, the labwc theme, the icon theme, the default apps and the
# Inter font.

include(GNUInstallDirs)

set(FREESBEE_LABWC_CONFIG_DIR "${CMAKE_INSTALL_FULL_DATADIR}/freesbee/labwc")

configure_file(freesbee-session.in freesbee-session @ONLY)

# freesbee-labwc-config: labwc's configuration from freesbee's files and
# settings.ini (labwcconfig.h). The shell links the same code, to regenerate
# it when settings change.
find_package(Qt6 REQUIRED COMPONENTS Xml)
add_library(FreesbeeLabwcConfig STATIC labwcconfig.h labwcconfig.cpp)
target_include_directories(FreesbeeLabwcConfig PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_definitions(FreesbeeLabwcConfig PRIVATE
    FREESBEE_LABWC_CONFIG_DIR="${FREESBEE_LABWC_CONFIG_DIR}")
target_link_libraries(FreesbeeLabwcConfig PUBLIC Qt6::Core PRIVATE Qt6::Xml FreesbeeUI)

qt_add_executable(freesbee-labwc-config labwc-config-main.cpp)
target_link_libraries(freesbee-labwc-config PRIVATE FreesbeeLabwcConfig)
install(TARGETS freesbee-labwc-config RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
configure_file(freesbee.desktop.in freesbee.desktop @ONLY)

install(PROGRAMS ${CMAKE_CURRENT_BINARY_DIR}/freesbee-session
    DESTINATION ${CMAKE_INSTALL_BINDIR})
# The terminal chosen in settings, for labwc's Super+Return; Freesbee's look
# in GSettings, for other apps (the shell runs it).
install(PROGRAMS freesbee-open-terminal freesbee-gtk-settings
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
# The title bar buttons are Phosphor icons (as in the apps), written by
# tools/labwc-theme-icons.py; Phosphor's MIT license goes beside them.
set(_labwc_theme_files themerc Phosphor-MIT.txt)
foreach(_button close iconify max max_toggled)
    foreach(_state active inactive)
        list(APPEND _labwc_theme_files ${_button}-${_state}.svg ${_button}_hover-${_state}.svg)
    endforeach()
endforeach()
# Dark mode has a theme of its own, the same files in its colors, which
# freesbee-labwc-config names in rc.xml while dark mode is on.
foreach(_theme freesbee:labwc-theme freesbee-dark:labwc-theme-dark)
    string(REPLACE ":" ";" _theme ${_theme})
    list(GET _theme 0 _name)
    list(GET _theme 1 _dir)
    list(TRANSFORM _labwc_theme_files PREPEND ${PROJECT_SOURCE_DIR}/config/${_dir}/ OUTPUT_VARIABLE _files)
    install(FILES ${_files} DESTINATION ${CMAKE_INSTALL_DATADIR}/themes/${_name}/labwc)
endforeach()

# Which desktop portal backend serves which portal (file chooser, colour
# scheme, screen sharing) in a Freesbee session.
install(FILES ${PROJECT_SOURCE_DIR}/config/xdg-desktop-portal/freesbee-portals.conf
    DESTINATION ${CMAKE_INSTALL_DATADIR}/xdg-desktop-portal)

# The icon theme, freesbee: the desktop's folders, files and trash for GTK
# and Qt apps and their file dialogs, over Adwaita (tools/icon-theme.py).
# freesbee-gtk-settings points GTK at it, and Qt apps follow GTK.
install(DIRECTORY ${PROJECT_SOURCE_DIR}/config/icon-theme/
    DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/freesbee)

# The sound theme, Nectar: the notification, the bell, the volume, the low
# battery and the rest, by their freedesktop names, over the freedesktop
# theme (tools/sound-theme.py).
install(DIRECTORY ${PROJECT_SOURCE_DIR}/config/sound-theme/
    DESTINATION ${CMAKE_INSTALL_DATADIR}/sounds/nectar)

# Default apps (the file manager) for xdg-open, which looks for
# freesbee-mimeapps.list under $XDG_DATA_DIRS/applications.
install(FILES ${PROJECT_SOURCE_DIR}/config/mime/freesbee-mimeapps.list
    DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)

# Inter, for labwc's window titles, menus and window switcher (rc.xml). The
# apps load it from Mahina's resources, but labwc only sees installed fonts,
# and a fresh FreeBSD install has none. fontconfig finds it under share/fonts.
# An installed Mahina (FREESBEE_USE_SYSTEM_MAHINA) puts it in share/fonts/Mahina.
if(TARGET Mahina)
    get_target_property(_mahina_dir Mahina SOURCE_DIR)
    set(_inter "${_mahina_dir}/assets/fonts/InterVariable.ttf")
    if(EXISTS "${_inter}")
        install(FILES "${_inter}" "${_mahina_dir}/assets/fonts/licenses/Inter-OFL.txt"
            DESTINATION ${CMAKE_INSTALL_DATADIR}/fonts/freesbee)
    else()
        message(STATUS "freesbee: Inter not found in Mahina's sources; labwc will use another font")
    endif()
endif()
