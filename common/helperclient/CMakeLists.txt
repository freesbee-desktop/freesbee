# FreesbeeHelperClient: the client side of freesbee-helperd (helper/), for
# Settings (system changes) and the shell (Wi-Fi in quick settings).

find_package(Qt6 REQUIRED COMPONENTS Network)
add_library(FreesbeeHelperClient STATIC systemhelper.h systemhelper.cpp)
target_include_directories(FreesbeeHelperClient PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(FreesbeeHelperClient PUBLIC Qt6::Core Qt6::Network)
set_target_properties(FreesbeeHelperClient PROPERTIES AUTOMOC ON)

# Freesbee.Helper: SystemHelper as a QML singleton and the password sheet,
# for the apps that change the system (Settings, Packages). One module, so an
# app has one SystemHelper (one connection, one authorization).
qt_add_library(FreesbeeHelperQml STATIC)
qt_add_qml_module(FreesbeeHelperQml
    URI Freesbee.Helper
    VERSION 1.0
    OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/qml/Freesbee/Helper
    DEPENDENCIES TARGET FreesbeeUI
    QML_FILES
        AuthSheet.qml
    SOURCES
        systemhelperforeign.h
)
target_link_libraries(FreesbeeHelperQml PUBLIC Qt6::Quick FreesbeeHelperClient FreesbeeUI::FreesbeeUI)

add_library(FreesbeeHelperQml_All INTERFACE)
target_link_libraries(FreesbeeHelperQml_All INTERFACE
    FreesbeeHelperQml FreesbeeHelperQmlplugin FreesbeeHelperQmlplugin_init)
