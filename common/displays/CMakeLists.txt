# FreesbeeDisplays: the screens over wlr-output-management, for Settings →
# Displays (changes) and the shell (saved setups on login and hotplug).
# The protocol file is copied from wlr-protocols. Without Qt's Wayland client
# it builds as a stub that reports no screens.

add_library(FreesbeeDisplays STATIC displays.h displays.cpp)
target_include_directories(FreesbeeDisplays PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(FreesbeeDisplays PUBLIC Qt6::Core Qt6::Qml)

if(Qt6WaylandClient_FOUND)
    enable_language(C)
    qt6_generate_wayland_protocol_client_sources(FreesbeeDisplays FILES
        ${CMAKE_CURRENT_SOURCE_DIR}/wlr-output-management-unstable-v1.xml)
    target_link_libraries(FreesbeeDisplays PUBLIC Qt6::WaylandClient)
    target_compile_definitions(FreesbeeDisplays PRIVATE FREESBEE_HAVE_WAYLAND)
endif()
