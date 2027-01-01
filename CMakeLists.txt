cmake_minimum_required(VERSION 3.21)
project(freesbee VERSION 0.47.0
    HOMEPAGE_URL "https://github.com/freesbee-desktop/freesbee"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# When an app pulls freesbee into its own build (FetchContent), only FreesbeeUI
# is built: the shell and the examples are skipped.
option(FREESBEE_BUILD_SHELL "Build freesbee-shell" ${PROJECT_IS_TOP_LEVEL})
option(FREESBEE_BUILD_APPS "Build the freesbee apps" ${PROJECT_IS_TOP_LEVEL})
option(FREESBEE_BUILD_EXAMPLES "Build the example apps" ${PROJECT_IS_TOP_LEVEL})

# Freesbee's own apps share one copy of Mahina and FreesbeeUI as shared
# libraries: static, each executable carried about 30 MB of Mahina. An app
# that pulls freesbee into its own build stays static and self-contained.
option(FREESBEE_SHARED "Build Mahina and FreesbeeUI as shared libraries" ${PROJECT_IS_TOP_LEVEL})

include(GNUInstallDirs)
if(FREESBEE_SHARED)
    # Private to freesbee, so they cannot clash with a Mahina installed for
    # something else. Executables find them through $ORIGIN, wherever the
    # prefix is (FreeBSD's rtld and glibc's both expand it).
    set(FREESBEE_LIBDIR "${CMAKE_INSTALL_LIBDIR}/freesbee")
    file(RELATIVE_PATH _freesbee_bin_to_lib
        "/${CMAKE_INSTALL_BINDIR}" "/${FREESBEE_LIBDIR}")
    set(CMAKE_INSTALL_RPATH "$ORIGIN/${_freesbee_bin_to_lib}")
    set(MAHINA_SHARED ON CACHE BOOL "Set by freesbee (FREESBEE_SHARED)" FORCE)
endif()

find_package(Qt6 6.5 REQUIRED COMPONENTS Gui Qml Quick)
qt_standard_project_setup(REQUIRES 6.5)

# Lets qt_add_qml_module take DEPENDENCIES TARGET (Qt 6.8+). Without it the
# build still works, but qmllint/qmlcachegen cannot see Mahina's types.
if(QT_KNOWN_POLICY_QTP0005)
    qt_policy(SET QTP0005 NEW)
endif()
# Optional: D-Bus for app menus in the top bar, Wayland client for the shell's
# window list and workspaces. Found here so every target that links them
# (the shell, and the preview through it) sees the same imported targets.
find_package(Qt6 QUIET COMPONENTS DBus WaylandClient)
# Protocol code generated for the shell stays private to it (known once the
# Wayland client is found).
if(QT_KNOWN_POLICY_QTP0006)
    qt_policy(SET QTP0006 NEW)
endif()

# ---------------------------------------------------------------- Mahina
option(FREESBEE_USE_SYSTEM_MAHINA "Use an installed Mahina (find_package) instead of fetching it" OFF)
# Mahina 0.45.34: MAHINA_SHARED, Mahina::All in the build tree, the
# model-fed FileManager (framed: false) the Files app builds on,
# ContextMenu.popup, a SearchInput that takes focus, and the CodeEditor
# (word wrap, edit API), TabDock (modified dot, "+") and ToolBar icons the
# text editor uses, and a MenuBar whose items size without their parent (the
# top bar's menus), and an install with MahinaExtras and Inter (the FreeBSD
# port builds against an installed Mahina), menus that cast a Shadow, and a
# FileManager that shows a displayName (the standard folders in the user's
# language).
# Not a cache variable: a cached pin would stay in existing build directories
# when it changes here. FREESBEE_MAHINA_TAG overrides it.
set(_freesbee_mahina_pin "0.45.34")
set(FREESBEE_MAHINA_TAG "" CACHE STRING "Mahina tag or commit to fetch instead of the pinned one")
if(FREESBEE_MAHINA_TAG)
    set(_freesbee_mahina_tag ${FREESBEE_MAHINA_TAG})
else()
    set(_freesbee_mahina_tag v${_freesbee_mahina_pin})   # tags are vX.Y.Z
endif()

# Mahina::All links what either build of Mahina needs, static or shared.
if(TARGET Mahina)
    # Already provided by an enclosing project.
elseif(FREESBEE_USE_SYSTEM_MAHINA)
    # At least the pinned version (a FreeBSD port, x11-toolkits/mahina).
    find_package(Mahina ${_freesbee_mahina_pin} REQUIRED)
else()
    include(FetchContent)
    # MahinaExtras: the syntax highlighter the text editor colors code with.
    set(MAHINA_EXTRAS ON)
    FetchContent_Declare(Mahina
        GIT_REPOSITORY https://github.com/ajunior/mahina.git
        GIT_TAG        ${_freesbee_mahina_tag}
    )
    FetchContent_MakeAvailable(Mahina)
endif()
set(FREESBEE_MAHINA_LIBS Mahina::All)

# Ships the fetched Mahina with freesbee. An installed one (system Mahina) is
# its own package's to install.
if(FREESBEE_SHARED AND TARGET Mahina)
    install(TARGETS Mahina LIBRARY DESTINATION ${FREESBEE_LIBDIR} NAMELINK_SKIP)
endif()

add_subdirectory(ui)
add_subdirectory(common/displays)
add_subdirectory(common/helperclient)
add_subdirectory(common/power)
add_subdirectory(common/sound)

# ---------------------------------------------------------------- Apps
if(FREESBEE_BUILD_APPS)
    add_subdirectory(apps/calculator)
    add_subdirectory(apps/text-editor)
    add_subdirectory(apps/filemanager)
    add_subdirectory(apps/settings)
    add_subdirectory(apps/help)
    add_subdirectory(apps/packages)
    add_subdirectory(apps/screenshot)
endif()

# ---------------------------------------------------------------- Shell
if(FREESBEE_BUILD_SHELL)
    # Pins the bars to the screen edges on wlroots compositors (labwc, sway).
    # Without it the shell opens the bars as plain windows, which is handy
    # for development inside another desktop.
    find_package(LayerShellQt QUIET)
    if(LayerShellQt_FOUND)
        message(STATUS "freesbee: LayerShellQt found, bars will use layer-shell")
    else()
        message(STATUS "freesbee: LayerShellQt NOT found, bars will open as plain windows")
    endif()

    add_subdirectory(shell)
    add_subdirectory(session)
    add_subdirectory(lock)
    add_subdirectory(helper)

    install(FILES
        assets/wallpapers/freesbee-signature-dark.png
        assets/wallpapers/freesbee-signature-light.png
        DESTINATION ${CMAKE_INSTALL_DATADIR}/freesbee/wallpapers)

    # Desktop preview: needs both the shell and the apps it shows.
    if(FREESBEE_BUILD_APPS)
        add_subdirectory(tools/desktop-preview)
    endif()
endif()

if(FREESBEE_BUILD_EXAMPLES)
    add_subdirectory(examples/hello-freesbee)
endif()

# Last: it reads the sources of the targets above.
add_subdirectory(translations)
