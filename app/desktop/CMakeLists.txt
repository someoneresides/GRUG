cmake_minimum_required(VERSION 3.22)
project(GRUGChat VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 6.12 REQUIRED COMPONENTS Quick QuickControls2)
qt_standard_project_setup(REQUIRES 6.8)

qt_add_executable(grug_chat WIN32
    main.cpp
    chatcontroller.cpp
    chatcontroller.hpp
)

qt_add_qml_module(grug_chat
    URI Grug.Desktop
    VERSION 1.0
    QML_FILES Main.qml
)

target_link_libraries(grug_chat PRIVATE Qt6::Quick Qt6::QuickControls2)
target_compile_definitions(grug_chat PRIVATE
    GRUG_SOURCE_ROOT="${CMAKE_CURRENT_SOURCE_DIR}/../.."
)
