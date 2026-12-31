# freesbee-desktop-preview: the desktop in one window, built from the real shell and
# app QML, for design reviews and screenshots. Not installed.

qt_add_executable(freesbee-desktop-preview main.cpp measure.cpp measure.h)

qt_add_qml_module(freesbee-desktop-preview
    URI Freesbee.Preview
    VERSION 1.0
    DEPENDENCIES TARGET FreesbeeUI
    QML_FILES
        DesktopPreview.qml
        WindowDecoration.qml
)

target_link_libraries(freesbee-desktop-preview PRIVATE FreesbeeShell_All FreesbeeCalculator_All FreesbeeTextEditor_All FreesbeeLock_All)
