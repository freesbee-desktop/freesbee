# freesbee-calculator. The QML lives in a static library (Freesbee.Calculator)
# so the desktop preview can show the same view the app does.

qt_add_library(FreesbeeCalculator STATIC)

qt_add_qml_module(FreesbeeCalculator
    URI Freesbee.Calculator
    VERSION 1.0
    OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/qml/Freesbee/Calculator
    DEPENDENCIES TARGET FreesbeeUI
    QML_FILES
        CalculatorEngine.qml
        CalculatorView.qml
        Main.qml
)

target_link_libraries(FreesbeeCalculator PUBLIC Qt6::Quick FreesbeeUI::FreesbeeUI)

add_library(FreesbeeCalculator_All INTERFACE)
target_link_libraries(FreesbeeCalculator_All INTERFACE
    FreesbeeCalculator FreesbeeCalculatorplugin FreesbeeCalculatorplugin_init)

qt_add_executable(freesbee-calculator main.cpp)
target_link_libraries(freesbee-calculator PRIVATE FreesbeeCalculator_All)

include(GNUInstallDirs)
install(TARGETS freesbee-calculator RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES freesbee-calculator.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES freesbee-calculator.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
