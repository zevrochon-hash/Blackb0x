cmake_minimum_required(VERSION 3.20)

# GUI components
qt_add_executable(Blackb0xQt
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    deviceicon.cpp
    deviceicon.h
    dfuhelper.cpp
    dfuhelper.h
    dfuhelper.ui
)

target_link_libraries(Blackb0xQt PRIVATE
    blackb0x_core
    mobiledevice_includes
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Network
    Qt6::Concurrent
)

# Resources
qt_add_resources(Blackb0xQt "${CMAKE_SOURCE_DIR}/resources.qrc")

# Set application properties
set_target_properties(Blackb0xQt PROPERTIES
    MACOSX_BUNDLE_GUI_IDENTIFIER "com.nsspiral.Blackb0x"
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    WIN32_EXECUTABLE TRUE
)

# Installation
install(TARGETS Blackb0xQt
    RUNTIME DESTINATION bin
    BUNDLE DESTINATION .
)
