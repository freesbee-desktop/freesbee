# Translations: one Qt Linguist file per language for every program
# (translations/freesbee_<lang>.ts), compiled to .qm files that FreesbeeUI
# loads at start (Freesbee::prepareEngine) for the user's language. Needs
# Qt's LinguistTools (qt6-tools on FreeBSD); without it Freesbee builds in
# English only.
#
# To add or refresh the strings after changing the sources:
#   cmake --build build --target update_translations
# then translate in Qt Linguist (linguist translations/freesbee_pt_BR.ts).

find_package(Qt6 6.7 QUIET COMPONENTS LinguistTools)
if(NOT Qt6LinguistTools_FOUND)
    message(STATUS "freesbee: Qt LinguistTools (6.7+) NOT found, building without translations")
    return()
endif()

set(freesbee_ts_files ${CMAKE_CURRENT_SOURCE_DIR}/freesbee_pt_BR.ts)

# Every target whose sources hold user-facing strings.
set(freesbee_translated_targets FreesbeeUI FreesbeeHelperClient FreesbeeHelperQml)
foreach(target IN ITEMS
        FreesbeeCalculator FreesbeeTextEditor FreesbeeFileManager FreesbeeSettingsApp
        FreesbeeHelp FreesbeePackages FreesbeeScreenshot FreesbeeCapture freesbee-screenshot FreesbeeShell freesbee-shell FreesbeeLock freesbee-lock)
    if(TARGET ${target})
        list(APPEND freesbee_translated_targets ${target})
    endif()
endforeach()

qt_add_lupdate(
    SOURCE_TARGETS ${freesbee_translated_targets}
    TS_FILES ${freesbee_ts_files}
    NO_GLOBAL_TARGET
    LUPDATE_TARGET update_translations
    OPTIONS -no-obsolete -locations relative)

qt_add_lrelease(
    TS_FILES ${freesbee_ts_files}
    QM_FILES_OUTPUT_VARIABLE freesbee_qm_files
    OPTIONS -silent)

# Built with everything else, into build/translations, where programs run
# from the build tree find them.
set_source_files_properties(${freesbee_qm_files} PROPERTIES GENERATED TRUE)
add_custom_target(freesbee_translations ALL DEPENDS ${freesbee_qm_files})
foreach(qm IN LISTS freesbee_qm_files)
    get_filename_component(name ${qm} NAME)
    add_custom_command(TARGET freesbee_translations POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${qm} ${CMAKE_BINARY_DIR}/translations/${name})
endforeach()

include(GNUInstallDirs)
install(FILES ${freesbee_qm_files} DESTINATION ${CMAKE_INSTALL_DATADIR}/freesbee/translations)
