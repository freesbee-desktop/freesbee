cmake_minimum_required(VERSION 3.21)
project(freesbee VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# When an app pulls freesbee into its own build (FetchContent), only FreesbeeUI
# is built: the shell and the examples are skipped.
option(FREESBEE_BUILD_SHELL "Build freesbee-shell" ${PROJECT_IS_TOP_LEVEL})
option(FREESBEE_BUILD_APPS "Build the freesbee apps" ${PROJECT_IS_TOP_LEVEL})
option(FREESBEE_BUILD_EXAMPLES "Build the example apps" ${PROJECT_IS_TOP_LEVEL})

find_package(Qt6 6.5 REQUIRED COMPONENTS Gui Qml Quick)
qt_standard_project_setup(REQUIRES 6.5)

# Lets qt_add_qml_module take DEPENDENCIES TARGET (Qt 6.8+). Without it the
# build still works, but qmllint/qmlcachegen cannot see Mahina's types.
if(QT_KNOWN_POLICY_QTP0005)
    qt_policy(SET QTP0005 NEW)
endif()

# ---------------------------------------------------------------- Mahina
option(FREESBEE_USE_SYSTEM_MAHINA "Use an installed Mahina (find_package) instead of fetching it" OFF)
# Mahina main after #63 (Tonal/Neutral buttons, Button.radius). Switch to the
# next release tag once it is out.
set(FREESBEE_MAHINA_TAG "c57a856fb63d640d8a6fe0410310d7ff1db4aa8c" CACHE STRING "Mahina tag or commit used by FetchContent")

if(TARGET Mahina)
    # Already provided by an enclosing project.
    set(FREESBEE_MAHINA_LIBS Mahina Mahinaplugin Mahinaplugin_init)
elseif(FREESBEE_USE_SYSTEM_MAHINA)
    find_package(Mahina REQUIRED)
    set(FREESBEE_MAHINA_LIBS Mahina::All)
else()
    include(FetchContent)
    FetchContent_Declare(Mahina
        GIT_REPOSITORY https://github.com/ajunior/mahina.git
        GIT_TAG        ${FREESBEE_MAHINA_TAG}
    )
    FetchContent_MakeAvailable(Mahina)
    set(FREESBEE_MAHINA_LIBS Mahina Mahinaplugin Mahinaplugin_init)
endif()

add_subdirectory(ui)

# ---------------------------------------------------------------- Apps
if(FREESBEE_BUILD_APPS)
    add_subdirectory(apps/calculator)
    add_subdirectory(apps/text-editor)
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

    # Desktop preview: needs both the shell and the apps it shows.
    if(FREESBEE_BUILD_APPS)
        add_subdirectory(tools/desktop-preview)
    endif()
endif()

if(FREESBEE_BUILD_EXAMPLES)
    add_subdirectory(examples/hello-freesbee)
endif()
