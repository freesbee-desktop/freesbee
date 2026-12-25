# FreesbeePower: battery, charger and screen brightness on FreeBSD
# (acpi_battery(4), backlight(9)), for the shell and Settings → Energy.
# Outside FreeBSD everything reads as unavailable.

add_library(FreesbeePower STATIC power.h power.cpp)
target_include_directories(FreesbeePower PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(FreesbeePower PUBLIC Qt6::Core)

find_package(Qt6 QUIET COMPONENTS Test)
if(TARGET Qt6::Test)
    qt_add_executable(tst_power tests/tst_power.cpp)
    target_link_libraries(tst_power PRIVATE FreesbeePower Qt6::Test)
endif()
