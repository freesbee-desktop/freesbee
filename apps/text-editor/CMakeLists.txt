# Text editor. For now only the view, shown by the desktop preview; the
# freesbee-text-editor executable comes once it can open and save files.

qt_add_library(FreesbeeTextEditor STATIC)

qt_add_qml_module(FreesbeeTextEditor
    URI Freesbee.TextEditor
    VERSION 1.0
    OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/qml/Freesbee/TextEditor
    DEPENDENCIES TARGET FreesbeeUI
    QML_FILES
        TextEditorView.qml
)

target_link_libraries(FreesbeeTextEditor PUBLIC Qt6::Quick FreesbeeUI::FreesbeeUI)

add_library(FreesbeeTextEditor_All INTERFACE)
target_link_libraries(FreesbeeTextEditor_All INTERFACE
    FreesbeeTextEditor FreesbeeTextEditorplugin FreesbeeTextEditorplugin_init)
