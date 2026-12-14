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
        application.cpp
    )
    set_target_properties(FreesbeeUI PROPERTIES
        VERSION   ${PROJECT_VERSION}
        SOVERSION ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR})
    target_compile_definitions(FreesbeeUI PUBLIC FREESBEE_UI_SHARED PRIVATE FREESBEE_UI_BUILDING)
    install(TARGETS FreesbeeUI LIBRARY DESTINATION ${FREESBEE_LIBDIR} NAMELINK_SKIP)
else()
    qt_add_library(FreesbeeUI STATIC
        include/freesbee/application.h
        application.cpp
    )
endif()

# Only FREESBEE_UI_EXPORT functions and the QML registration are exported, as in
# Mahina: the QML compiled to C++ would otherwise export thousands of symbols
# the dynamic loader has to read at every start.
set_target_properties(FreesbeeUI PROPERTIES
    CXX_VISIBILITY_PRESET   hidden
    VISIBILITY_INLINES_HIDDEN ON)

target_include_directories(FreesbeeUI PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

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
        FreesbeeTheme.qml
        FreesbeeWindow.qml
        Logo.qml
        LogoMark.qml
)

target_link_libraries(FreesbeeUI PUBLIC Qt6::Gui Qt6::Qml Qt6::Quick ${FREESBEE_MAHINA_LIBS})

# The one target apps link against: the library and Mahina, plus the static
# QML plugin when static. Shared, the plugin is optional and the types register
# as the library loads; apps call Freesbee::prepareEngine, so the linker keeps it.
add_library(FreesbeeUI_All INTERFACE)
target_link_libraries(FreesbeeUI_All INTERFACE FreesbeeUI ${FREESBEE_MAHINA_LIBS})
if(NOT FREESBEE_SHARED)
    target_link_libraries(FreesbeeUI_All INTERFACE FreesbeeUIplugin FreesbeeUIplugin_init)
endif()
add_library(FreesbeeUI::FreesbeeUI ALIAS FreesbeeUI_All)
