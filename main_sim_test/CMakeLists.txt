cmake_minimum_required(VERSION 3.21)
project(NOVA_SmartCleaningRobot VERSION 4.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets OpenGL OpenGLWidgets)

qt_add_executable(NOVA
    main.cpp
    Core/Room.h Core/Room.cpp
    Core/Robot.h Core/Robot.cpp
    Core/CleaningRobot.h Core/CleaningRobot.cpp
    Core/CleaningStrategy.h
    Core/HighestDirtStrategy.h Core/HighestDirtStrategy.cpp
    Core/CleaningSystem.h Core/CleaningSystem.cpp
    GUI/MeshVertex.h GUI/MeshAssetLoader.h GUI/MeshAssetLoader.cpp
    GUI/Scene3DWidget.h GUI/Scene3DWidget.cpp
    GUI/MainMenuWindow.h GUI/MainMenuWindow.cpp
    GUI/MainWindow.h GUI/MainWindow.cpp
)

target_include_directories(NOVA PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(NOVA PRIVATE Qt6::Widgets Qt6::OpenGL Qt6::OpenGLWidgets)

if(WIN32)
    set_target_properties(NOVA PROPERTIES WIN32_EXECUTABLE TRUE)
endif()

file(COPY ${CMAKE_CURRENT_SOURCE_DIR}/assets DESTINATION ${CMAKE_CURRENT_BINARY_DIR})
