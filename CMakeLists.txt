cmake_minimum_required(VERSION 3.25.1)

project(RaycasterEngine VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_PREFIX_PATH "$ENV{Qt6_DIR}")

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

set(EXTERNAL_DIR "${CMAKE_CURRENT_SOURCE_DIR}/External")
set(QT_IMGUI_DIR "${EXTERNAL_DIR}/qtimgui")

set(LIBS
    debug imguid optimized imgui
    debug qt_imgui_widgetsd optimized qt_imgui_widgets
)

find_package(Qt6 REQUIRED COMPONENTS Core Widgets OpenGL Gui OpenGLWidgets)

add_compile_options(/bigobj)

file(GLOB SOURCES Source/*.cpp RaycasterEngine.qrc)

add_executable(RaycasterEngine ${SOURCES})

target_include_directories(RaycasterEngine PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source" "${QT_IMGUI_DIR}/include")

target_link_directories(RaycasterEngine PRIVATE "${QT_IMGUI_DIR}/lib")

target_link_libraries(RaycasterEngine Qt6::Core Qt6::Widgets Qt6::OpenGL Qt6::OpenGLWidgets ${LIBS})

add_custom_command(TARGET RaycasterEngine
    POST_BUILD COMMAND
    Qt6::windeployqt
    --dir "$<TARGET_FILE_DIR:RaycasterEngine>"
    "$<TARGET_FILE_DIR:RaycasterEngine>/$<TARGET_FILE_NAME:RaycasterEngine>"
)
