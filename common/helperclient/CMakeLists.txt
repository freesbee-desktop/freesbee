# FreesbeeHelperClient: the client side of freesbee-helperd (helper/), for
# Settings (system changes) and the shell (Wi-Fi in quick settings).

find_package(Qt6 REQUIRED COMPONENTS Network)
add_library(FreesbeeHelperClient STATIC systemhelper.h systemhelper.cpp)
target_include_directories(FreesbeeHelperClient PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(FreesbeeHelperClient PUBLIC Qt6::Core Qt6::Network)
set_target_properties(FreesbeeHelperClient PROPERTIES AUTOMOC ON)
