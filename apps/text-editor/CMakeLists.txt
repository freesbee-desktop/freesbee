# freesbee-text-editor, shown as "Text Editor". The QML and the file helper
# live in a static library (Freesbee.TextEditor), as for the other apps, so
# the desktop preview can show the same view (with sample documents).

qt_add_library(FreesbeeTextEditor STATIC)

qt_add_qml_module(FreesbeeTextEditor
    URI Freesbee.TextEditor
    VERSION 1.0
    OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/qml/Freesbee/TextEditor
    DEPENDENCIES TARGET FreesbeeUI
    QML_FILES
        TextEditorView.qml
        EditorPage.qml
        Main.qml
    SOURCES
        textfiles.h
        textfiles.cpp
        syntaxhighlighting.h
)

target_link_libraries(FreesbeeTextEditor PUBLIC Qt6::Quick FreesbeeUI::FreesbeeUI)

# Code is colored by MahinaExtras' SyntaxHighlighter when Mahina was built
# with it (a fetched Mahina is; an installed one has Mahina::ExtrasLibrary
# when installed with MAHINA_EXTRAS); otherwise a stand-in leaves it plain.
if(TARGET MahinaExtras)
    target_link_libraries(FreesbeeTextEditor PUBLIC MahinaExtras)
    target_compile_definitions(FreesbeeTextEditor PUBLIC FREESBEE_HAVE_HIGHLIGHTER=1)
elseif(TARGET Mahina::ExtrasLibrary)
    target_link_libraries(FreesbeeTextEditor PUBLIC Mahina::ExtrasLibrary)
    target_compile_definitions(FreesbeeTextEditor PUBLIC FREESBEE_HAVE_HIGHLIGHTER=1)
else()
    message(STATUS "freesbee: MahinaExtras NOT found, the text editor will not color code")
endif()

add_library(FreesbeeTextEditor_All INTERFACE)
target_link_libraries(FreesbeeTextEditor_All INTERFACE
    FreesbeeTextEditor FreesbeeTextEditorplugin FreesbeeTextEditorplugin_init)

qt_add_executable(freesbee-text-editor main.cpp)
target_link_libraries(freesbee-text-editor PRIVATE FreesbeeTextEditor_All)

include(GNUInstallDirs)
install(TARGETS freesbee-text-editor RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES freesbee-text-editor.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES freesbee-text-editor.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
