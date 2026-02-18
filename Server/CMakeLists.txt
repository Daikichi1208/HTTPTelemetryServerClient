cmake_minimum_required(VERSION 3.16)

project(Server VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS
    Quick
    Core
    Network
)

qt_standard_project_setup(REQUIRES 6.5)

qt_add_executable(server
    main.cpp
    JsonFramer.cpp
    JsonFramer.h
    clientsession.cpp
    clientsession.h
    serverworker.cpp
    serverworker.h
    clientmodel.cpp
    clientmodel.h
    datamodel.cpp
    datamodel.h
)

target_include_directories(server PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

qt_add_qml_module(server
    URI untitled
    QML_FILES
        Main.qml
)

target_link_libraries(server PRIVATE
    Qt6::Quick
    Qt6::Core
    Qt6::Network
)

# Qt for iOS sets MACOSX_BUNDLE_GUI_IDENTIFIER automatically since Qt 6.1.
# If you are developing for iOS or macOS you should consider setting an
# explicit, fixed bundle identifier manually though.
set_target_properties(server PROPERTIES
#    MACOSX_BUNDLE_GUI_IDENTIFIER com.example.server
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

include(GNUInstallDirs)
install(TARGETS server
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
