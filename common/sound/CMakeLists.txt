# FreesbeeSound: event sounds by their freedesktop names, from a sound theme
# (Nectar, config/sound-theme), played on OSS (sound(4)), and the main volume
# (the mixer), for the shell and Settings › Sound.
# Decoding the theme's Ogg Vorbis needs libvorbisfile, found with pkg-config.
# On FreeBSD it is required: a build without it plays nothing and says so
# nowhere. Elsewhere (the Linux preview) it is optional.

add_library(FreesbeeSound STATIC sound.h sound.cpp mixer.h mixer.cpp)
target_include_directories(FreesbeeSound PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(FreesbeeSound PUBLIC Qt6::Core)

find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
    pkg_check_modules(VORBISFILE QUIET IMPORTED_TARGET vorbisfile)
endif()
if(VORBISFILE_FOUND)
    target_link_libraries(FreesbeeSound PRIVATE PkgConfig::VORBISFILE)
    target_compile_definitions(FreesbeeSound PRIVATE FREESBEE_HAVE_VORBIS)
elseif(CMAKE_SYSTEM_NAME STREQUAL "FreeBSD")
    message(FATAL_ERROR "freesbee needs libvorbisfile (and pkg-config to find it) to play its sounds: "
                        "pkg install libvorbis pkgconf")
else()
    message(STATUS "freesbee: libvorbisfile NOT found, the shell will play no sounds")
endif()

find_package(Qt6 QUIET COMPONENTS Test)
if(TARGET Qt6::Test)
    qt_add_executable(tst_sound tests/tst_sound.cpp)
    target_link_libraries(tst_sound PRIVATE FreesbeeSound Qt6::Test)
    target_compile_definitions(tst_sound PRIVATE FREESBEE_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
endif()
