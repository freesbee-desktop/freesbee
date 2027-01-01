# FreesbeeUI: the layer between freesbee apps and Mahina.
#
# Apps and the shell import "Freesbee.UI", never Mahina directly, so the base
# can change without rewriting apps. Freesbee.UI re-exports Mahina's QML types
# (IMPORTS Mahina), so `import Freesbee.UI` is all an app needs.
#
# Shared or static together with Mahina (FREESBEE_SHARED): a shared FreesbeeUI
# over a static Mahina would give every app two copies of Mahina (and two
# Theme singletons).

if(FREESBEE_SHARED)
    qt_add_library(FreesbeeUI SHARED
        include/freesbee/application.h
        include/freesbee/export.h
        include/freesbee/probes.h
        include/freesbee/freesbeesettings.h
        include/freesbee/desktopfile.h
        include/freesbee/places.h
        application.cpp
        probes/probes.cpp
        probes/probes_qml.h
        settings/freesbeesettings.cpp
        desktop/desktopfile.cpp
        files/foldermodel.h
        files/foldermodel.cpp
        files/places.cpp
    )
    set_target_properties(FreesbeeUI PROPERTIES
        VERSION   ${PROJECT_VERSION}
        SOVERSION ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR})
    target_compile_definitions(FreesbeeUI PUBLIC FREESBEE_UI_SHARED PRIVATE FREESBEE_UI_BUILDING)
    install(TARGETS FreesbeeUI LIBRARY DESTINATION ${FREESBEE_LIBDIR} NAMELINK_SKIP)
else()
    qt_add_library(FreesbeeUI STATIC
        include/freesbee/application.h
        include/freesbee/export.h
        include/freesbee/probes.h
        include/freesbee/freesbeesettings.h
        include/freesbee/desktopfile.h
        include/freesbee/places.h
        application.cpp
        probes/probes.cpp
        probes/probes_qml.h
        settings/freesbeesettings.cpp
        desktop/desktopfile.cpp
        files/foldermodel.h
        files/foldermodel.cpp
        files/places.cpp
    )
endif()

# Menus in the top bar (MenuExport) and sounds (playSound): over D-Bus when
# Qt has it.
target_sources(FreesbeeUI PRIVATE
    include/freesbee/dbus.h
    menus/menuexport.h
    menus/menuexport.cpp
    help/apphelp.h
    help/apphelp.cpp
    instance/appinstance.h
    instance/appinstance.cpp
    include/freesbee/sound.h
    sound/sound.cpp)
find_package(Qt6 REQUIRED COMPONENTS Network)
target_link_libraries(FreesbeeUI PRIVATE Qt6::Network)
if(Qt6DBus_FOUND)
    target_link_libraries(FreesbeeUI PRIVATE Qt6::DBus)
    target_compile_definitions(FreesbeeUI PRIVATE FREESBEE_HAVE_DBUS)
else()
    message(STATUS "freesbee: Qt D-Bus NOT found, app menus stay out of the top bar")
endif()

# Run from the build tree, programs find the translations and default wallpapers there.
target_compile_definitions(FreesbeeUI PRIVATE
    FREESBEE_BUILD_TRANSLATIONS="${CMAKE_BINARY_DIR}/translations"
    FREESBEE_BUILD_WALLPAPERS="${CMAKE_SOURCE_DIR}/assets/wallpapers"
    FREESBEE_INSTALL_WALLPAPERS="${CMAKE_INSTALL_FULL_DATADIR}/freesbee/wallpapers"
)

# Only FREESBEE_UI_EXPORT functions and the QML registration are exported, as in
# Mahina: the QML compiled to C++ would otherwise export thousands of symbols
# the dynamic loader has to read at every start.
set_target_properties(FreesbeeUI PROPERTIES
    CXX_VISIBILITY_PRESET   hidden
    VISIBILITY_INLINES_HIDDEN ON)

target_include_directories(FreesbeeUI PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/probes ${CMAKE_CURRENT_SOURCE_DIR}/menus
            ${CMAKE_CURRENT_SOURCE_DIR}/help
            ${CMAKE_CURRENT_SOURCE_DIR}/instance
            ${CMAKE_CURRENT_SOURCE_DIR}/files
            # The QML type registrar includes headers by file name.
            ${CMAKE_CURRENT_SOURCE_DIR}/include/freesbee)

# ---------------------------------------------------------------- DTrace
# The probe sites (probes/sites.cpp) are an object library of their own,
# because on FreeBSD `dtrace -G` has to rewrite that object: it turns each probe
# call into no-ops DTrace can patch at run time, and writes an object with the
# provider's description that registers it when the library loads. Without
# dtrace, the sites compile to empty functions.
find_program(FREESBEE_DTRACE_EXECUTABLE dtrace)
if(CMAKE_SYSTEM_NAME STREQUAL "FreeBSD" AND FREESBEE_DTRACE_EXECUTABLE)
    set(_freesbee_dtrace_default ON)
else()
    set(_freesbee_dtrace_default OFF)
endif()
option(FREESBEE_DTRACE "Build the DTrace probes (FreeBSD)" ${_freesbee_dtrace_default})

add_library(FreesbeeProbeSites OBJECT probes/sites.h probes/sites.cpp)
# No Qt here, and no moc: the target must hold exactly the one object dtrace
# rewrites.
set_target_properties(FreesbeeProbeSites PROPERTIES
    AUTOMOC OFF
    AUTOUIC OFF
    AUTORCC OFF
    POSITION_INDEPENDENT_CODE ON
    CXX_VISIBILITY_PRESET hidden)

set(_freesbee_provider ${CMAKE_CURRENT_SOURCE_DIR}/probes/freesbee.d)
if(FREESBEE_DTRACE)
    set(_freesbee_probes_header ${CMAKE_CURRENT_BINARY_DIR}/freesbee_probes.h)
    set(_freesbee_probes_object ${CMAKE_CURRENT_BINARY_DIR}/freesbee_probes_dof.o)
    add_custom_command(
        OUTPUT ${_freesbee_probes_header}
        COMMAND ${FREESBEE_DTRACE_EXECUTABLE} -h -s ${_freesbee_provider} -o ${_freesbee_probes_header}
        DEPENDS ${_freesbee_provider}
        COMMENT "Generating the DTrace probe header")
    target_sources(FreesbeeProbeSites PRIVATE ${_freesbee_probes_header})
    target_include_directories(FreesbeeProbeSites PRIVATE ${CMAKE_CURRENT_BINARY_DIR})
    target_compile_definitions(FreesbeeProbeSites PRIVATE FREESBEE_HAVE_DTRACE)

    # dtrace -G rewrites the object it is given, so it gets a copy: rewriting the
    # compiler's own output would make an incremental build run it twice.
    set(_freesbee_sites_object ${CMAKE_CURRENT_BINARY_DIR}/freesbee_probe_sites.o)
    add_custom_command(
        OUTPUT ${_freesbee_sites_object} ${_freesbee_probes_object}
        COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_OBJECTS:FreesbeeProbeSites> ${_freesbee_sites_object}
        COMMAND ${FREESBEE_DTRACE_EXECUTABLE} -G -s ${_freesbee_provider} -o ${_freesbee_probes_object}
                ${_freesbee_sites_object}
        DEPENDS ${_freesbee_provider} $<TARGET_OBJECTS:FreesbeeProbeSites>
        COMMENT "Linking the DTrace probes")
    # In a static FreesbeeUI (FREESBEE_SHARED=OFF) nothing references the
    # provider object, so the final link leaves it out and the probes do not
    # register: they work in the shared build, the default.
    target_sources(FreesbeeUI PRIVATE ${_freesbee_sites_object} ${_freesbee_probes_object})
    message(STATUS "freesbee: DTrace probes enabled")
else()
    target_sources(FreesbeeUI PRIVATE $<TARGET_OBJECTS:FreesbeeProbeSites>)
endif()

set_source_files_properties(FreesbeeTheme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

if(TARGET Mahina)
    set(freesbee_mahina_dependency TARGET Mahina)
else()
    set(freesbee_mahina_dependency Mahina)
endif()

qt_add_qml_module(FreesbeeUI
    URI Freesbee.UI
    OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/qml/Freesbee/UI
    VERSION 1.0
    IMPORTS Mahina
    DEPENDENCIES ${freesbee_mahina_dependency}
    QML_FILES
        ElevationShadow.qml
        FreesbeeTheme.qml
        FreesbeeWindow.qml
        HiveBackdrop.qml
        HiveMark.qml
        LitEdge.qml
        Logo.qml
        LogoMark.qml
        Tagline.qml
        Wallpaper.qml
        FileChooser.qml
)

target_link_libraries(FreesbeeUI PUBLIC Qt6::Gui Qt6::Qml Qt6::Quick ${FREESBEE_MAHINA_LIBS})
# Part of FreesbeeUI's public contract: whatever links it builds as C++20 at
# least, even if it asks for less.
target_compile_features(FreesbeeUI PUBLIC cxx_std_20)

# The one target apps link against: the library and Mahina, plus the static
# QML plugin when static. Shared, the plugin is optional and the types register
# as the library loads; apps call Freesbee::prepareEngine, so the linker keeps it.
add_library(FreesbeeUI_All INTERFACE)
target_link_libraries(FreesbeeUI_All INTERFACE FreesbeeUI ${FREESBEE_MAHINA_LIBS})
if(NOT FREESBEE_SHARED)
    target_link_libraries(FreesbeeUI_All INTERFACE FreesbeeUIplugin FreesbeeUIplugin_init)
endif()
add_library(FreesbeeUI::FreesbeeUI ALIAS FreesbeeUI_All)

# ---------------------------------------------------------------- Package
# FreesbeeUI installed for apps in their own repositories (their ports build
# with find_package(FreesbeeUI), without fetching this repository): the
# headers, a CMake package and the QML module's qmldir and types (for
# qmlcachegen and qmllint). Only in the shared build over an installed Mahina,
# as the port builds: with a fetched Mahina there is no Mahina package for
# FreesbeeUI's to depend on. Before 1.0 the soname follows the minor version,
# so apps rebuild with each Freesbee release.
if(FREESBEE_SHARED AND NOT TARGET Mahina AND PROJECT_IS_TOP_LEVEL)
    set(_freesbee_ui_package_default ON)
else()
    set(_freesbee_ui_package_default OFF)
endif()
option(FREESBEE_INSTALL_UI_PACKAGE "Install FreesbeeUI's headers and CMake package" ${_freesbee_ui_package_default})
if(FREESBEE_INSTALL_UI_PACKAGE)
    if(NOT FREESBEE_SHARED OR TARGET Mahina)
        message(FATAL_ERROR "FREESBEE_INSTALL_UI_PACKAGE needs FREESBEE_SHARED and an installed Mahina (FREESBEE_USE_SYSTEM_MAHINA)")
    endif()
    include(CMakePackageConfigHelpers)
    set(_freesbee_ui_cmakedir "${CMAKE_INSTALL_LIBDIR}/cmake/FreesbeeUI")

    install(FILES
        include/freesbee/application.h
        include/freesbee/dbus.h
        include/freesbee/desktopfile.h
        include/freesbee/export.h
        include/freesbee/freesbeesettings.h
        include/freesbee/places.h
        include/freesbee/probes.h
        include/freesbee/sound.h
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/freesbee)

    get_target_property(_freesbee_ui_qml_dir FreesbeeUI QT_QML_MODULE_OUTPUT_DIRECTORY)
    install(FILES ${_freesbee_ui_qml_dir}/qmldir ${_freesbee_ui_qml_dir}/FreesbeeUI.qmltypes
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/qt6/qml/Freesbee/UI)

    configure_package_config_file(cmake/FreesbeeUIConfig.cmake.in
        ${CMAKE_CURRENT_BINARY_DIR}/FreesbeeUIConfig.cmake
        INSTALL_DESTINATION ${_freesbee_ui_cmakedir}
        PATH_VARS FREESBEE_LIBDIR CMAKE_INSTALL_INCLUDEDIR)
    # An app asking for 0.45 takes any later 0.x: its port rebuilds with each
    # Freesbee release (the soname follows the minor version), and a release
    # that changed the API it uses shows as a build error, not as a port that
    # cannot find FreesbeeUI. 1.0 is turned away until the app asks for it.
    write_basic_package_version_file(${CMAKE_CURRENT_BINARY_DIR}/FreesbeeUIConfigVersion.cmake
        VERSION ${PROJECT_VERSION}
        COMPATIBILITY SameMajorVersion)
    install(FILES
        ${CMAKE_CURRENT_BINARY_DIR}/FreesbeeUIConfig.cmake
        ${CMAKE_CURRENT_BINARY_DIR}/FreesbeeUIConfigVersion.cmake
        DESTINATION ${_freesbee_ui_cmakedir})
endif()

# Tests, only in freesbee's own build (not when an app fetches it).
if(PROJECT_IS_TOP_LEVEL)
    find_package(Qt6 QUIET COMPONENTS Test)
endif()
if(PROJECT_IS_TOP_LEVEL AND TARGET Qt6::Test)
    qt_add_executable(tst_desktopfile tests/tst_desktopfile.cpp)
    target_link_libraries(tst_desktopfile PRIVATE FreesbeeUI::FreesbeeUI Qt6::Test)
    qt_add_executable(tst_places tests/tst_places.cpp)
    target_link_libraries(tst_places PRIVATE FreesbeeUI::FreesbeeUI Qt6::Test)
endif()
