# hello-freesbee: the smallest freesbee app. Copy this folder to start a new one.
cmake_minimum_required(VERSION 3.21)
project(hello-freesbee VERSION 0.1.0 LANGUAGES CXX)

# Inside the freesbee source tree, FreesbeeUI already exists.
# Standalone, fetch freesbee: it then builds only FreesbeeUI (and Mahina).
if(NOT TARGET FreesbeeUI::FreesbeeUI)
    find_package(Qt6 6.5 REQUIRED COMPONENTS Quick)
    qt_standard_project_setup(REQUIRES 6.5)

    # TODO: point at the public freesbee repository once it exists.
    set(FREESBEE_GIT_REPOSITORY "https://github.com/freesbee-desktop/freesbee.git" CACHE STRING "freesbee git repository")
    set(FREESBEE_GIT_TAG "main" CACHE STRING "freesbee branch or tag")

    include(FetchContent)
    FetchContent_Declare(freesbee
        GIT_REPOSITORY ${FREESBEE_GIT_REPOSITORY}
        GIT_TAG        ${FREESBEE_GIT_TAG}
    )
    FetchContent_MakeAvailable(freesbee)
endif()

if(QT_KNOWN_POLICY_QTP0005)
    qt_policy(SET QTP0005 NEW)
endif()

qt_add_executable(hello-freesbee main.cpp)

qt_add_qml_module(hello-freesbee
    URI Hello
    VERSION 1.0
    DEPENDENCIES TARGET FreesbeeUI
    QML_FILES Main.qml
)

target_link_libraries(hello-freesbee PRIVATE Qt6::Quick FreesbeeUI::FreesbeeUI)

# A .desktop file and an icon are all it takes to show up in the app grid.
include(GNUInstallDirs)
install(TARGETS hello-freesbee RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES hello-freesbee.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES hello-freesbee.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
