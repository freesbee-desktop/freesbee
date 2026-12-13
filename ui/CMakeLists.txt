# FreesbeeUI: the layer between freesbee apps and Mahina.
#
# Apps and the shell import "Freesbee.UI", never Mahina directly, so the base
# can change without rewriting apps. Freesbee.UI re-exports Mahina's QML types
# (IMPORTS Mahina), so `import Freesbee.UI` is all an app needs.
#
# The library is STATIC because Mahina is static: a shared FreesbeeUI would
# give every app two copies of Mahina (and two Theme singletons).

qt_add_library(FreesbeeUI STATIC
    include/freesbee/application.h
    application.cpp
)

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

# The one target apps link against: the library, its static QML plugin and Mahina.
add_library(FreesbeeUI_All INTERFACE)
target_link_libraries(FreesbeeUI_All INTERFACE
    FreesbeeUI
    FreesbeeUIplugin
    FreesbeeUIplugin_init
    ${FREESBEE_MAHINA_LIBS}
)
add_library(FreesbeeUI::FreesbeeUI ALIAS FreesbeeUI_All)
