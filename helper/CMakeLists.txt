# freesbee-helperd: the privileged helper (root, started by rc.d). It does a
# fixed list of system changes for Settings after the user types their
# password. QtCore only. The protocol is described in server.h.

find_path(PAM_INCLUDE_DIR security/pam_appl.h)
find_library(PAM_LIBRARY pam)
if(NOT PAM_INCLUDE_DIR OR NOT PAM_LIBRARY)
    message(FATAL_ERROR "freesbee-helperd needs PAM (security/pam_appl.h and libpam): "
                        "part of FreeBSD's base system; set PAM_INCLUDE_DIR and PAM_LIBRARY elsewhere")
endif()

find_package(Qt6 REQUIRED COMPONENTS Network)

# The checks, apart, so the tests can use them without the server.
add_library(FreesbeeHelperOps STATIC operations.h operations.cpp wificonf.h wificonf.cpp updates.h updates.cpp packages.h packages.cpp)
target_link_libraries(FreesbeeHelperOps PUBLIC Qt6::Core Qt6::Network)
target_include_directories(FreesbeeHelperOps PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

qt_add_executable(freesbee-helperd main.cpp server.h server.cpp)
target_include_directories(freesbee-helperd PRIVATE ${PAM_INCLUDE_DIR})
target_link_libraries(freesbee-helperd PRIVATE FreesbeeHelperOps Qt6::Network ${PAM_LIBRARY})

install(TARGETS freesbee-helperd RUNTIME DESTINATION ${CMAKE_INSTALL_SBINDIR})
install(FILES pam/freesbee-helper DESTINATION ${CMAKE_INSTALL_SYSCONFDIR}/pam.d)
# rc.d scripts live in etc/rc.d under the prefix (/usr/local/etc/rc.d).
configure_file(rc.d/freesbee_helperd.in ${CMAKE_CURRENT_BINARY_DIR}/freesbee_helperd @ONLY)
install(PROGRAMS ${CMAKE_CURRENT_BINARY_DIR}/freesbee_helperd DESTINATION ${CMAKE_INSTALL_SYSCONFDIR}/rc.d)
# The default route on a link that works (#3): a devd rule (devd reads
# /usr/local/etc/devd) and the script it runs.
install(PROGRAMS route/freesbee-route DESTINATION ${CMAKE_INSTALL_LIBEXECDIR})
configure_file(route/freesbee-route.conf.in ${CMAKE_CURRENT_BINARY_DIR}/freesbee-route.conf @ONLY)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/freesbee-route.conf DESTINATION ${CMAKE_INSTALL_SYSCONFDIR}/devd)

find_package(Qt6 QUIET COMPONENTS Test)
if(TARGET Qt6::Test)
    qt_add_executable(tst_helper_operations tests/tst_operations.cpp)
    target_link_libraries(tst_helper_operations PRIVATE FreesbeeHelperOps Qt6::Test)
endif()
