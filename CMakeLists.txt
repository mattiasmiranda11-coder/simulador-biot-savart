cmake_minimum_required(VERSION 3.15)
project(SimuladorBiotSavart VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
include(CTest)

if(MSVC)
    add_compile_options(/W4 /WX)
else()
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()

option(ENABLE_GUI "Build the Qt desktop application when Qt Widgets is available" ON)

add_library(biot_savart_core
    src/fisica/BiotSavartSolver.cpp
    src/geometria/Bobina.cpp
    src/geometria/CableRecto.cpp
    src/geometria/EspiraCircular.cpp
)
target_include_directories(biot_savart_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")

if(BUILD_TESTING)
    add_executable(test_core tests/test_core.cpp)
    target_link_libraries(test_core PRIVATE biot_savart_core)
    add_test(NAME core_tests COMMAND test_core)
endif()

if(ENABLE_GUI)
    find_package(Qt6 COMPONENTS Widgets QUIET)
    if(Qt6_FOUND)
        set(QT_WIDGETS_TARGET Qt6::Widgets)
    else()
        find_package(Qt5 COMPONENTS Widgets QUIET)
        if(Qt5_FOUND)
            set(QT_WIDGETS_TARGET Qt5::Widgets)
        endif()
    endif()

    if(QT_WIDGETS_TARGET)
        add_executable(SimuladorBiotSavart
            src/main.cpp
            src/gui/ArrowRenderer.cpp
            src/gui/CanvasWidget.cpp
            src/gui/View3DProjection.cpp
            src/gui/View3DWidget.cpp
        )
        set_target_properties(SimuladorBiotSavart PROPERTIES AUTOMOC ON)
        target_include_directories(SimuladorBiotSavart PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/include"
            "${CMAKE_CURRENT_SOURCE_DIR}/src/gui"
        )
        target_link_libraries(SimuladorBiotSavart PRIVATE biot_savart_core ${QT_WIDGETS_TARGET})
    else()
        message(STATUS "Qt Widgets not found; building the core and tests only")
    endif()
endif()
