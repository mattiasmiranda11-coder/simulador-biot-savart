cmake_minimum_required(VERSION 3.15)
project(SimuladorBiotSavart VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

if(MSVC)
    set(FLAGS_ESTRICTOS /W4 /WX)
    set(FLAGS_GUI /W4)
else()
    set(FLAGS_ESTRICTOS -Wall -Wextra -Wpedantic -Werror)
    set(FLAGS_GUI -Wall -Wextra)
endif()

# Nucleo sin Qt: geometria, fisica y logica
file(GLOB_RECURSE CORE_SOURCES CONFIGURE_DEPENDS
     src/geometria/*.cpp src/fisica/*.cpp src/logica/*.cpp)
add_library(nucleo STATIC ${CORE_SOURCES})
target_include_directories(nucleo PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_options(nucleo PRIVATE ${FLAGS_ESTRICTOS})

# Pruebas automatizadas
enable_testing()

if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_espira.cpp)
    add_executable(test_fisica tests/test_espira.cpp)
    target_link_libraries(test_fisica PRIVATE nucleo)
    target_compile_options(test_fisica PRIVATE ${FLAGS_ESTRICTOS})
    add_test(NAME test_fisica COMMAND test_fisica)
endif()

if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_benchmark_espira.cpp)
    add_executable(test_benchmark_espira tests/test_benchmark_espira.cpp)
    target_link_libraries(test_benchmark_espira PRIVATE nucleo)
    target_compile_options(test_benchmark_espira PRIVATE ${FLAGS_ESTRICTOS})
    add_test(NAME test_benchmark_espira COMMAND test_benchmark_espira)
endif()

if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_logica_interfaz.cpp)
    add_executable(test_interfaz tests/test_logica_interfaz.cpp)
    target_link_libraries(test_interfaz PRIVATE nucleo)
    target_compile_options(test_interfaz PRIVATE ${FLAGS_ESTRICTOS})
    add_test(NAME test_interfaz COMMAND test_interfaz)
endif()

# Interfaz Qt Widgets
find_package(QT NAMES Qt6 Qt5 COMPONENTS Widgets QUIET)

if(QT_FOUND)
    find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

    set(GUI_SOURCES
        src/gui/CanvasProvisional.cpp
        src/gui/ControlPanel.cpp
        src/gui/PointInspectorWidget.cpp
        src/gui/VentanaPrincipal.cpp
        src/gui/ArrowRenderer.cpp
        src/gui/CanvasWidget.cpp
        src/gui/View3DProjection.cpp
        src/gui/View3DWidget.cpp
    )

    set(GUI_HEADERS
        include/gui/CanvasProvisional.hpp
        include/gui/ControlPanel.hpp
        include/gui/PointInspectorWidget.hpp
        include/gui/VentanaPrincipal.hpp
        src/gui/ArrowRenderer.hpp
        src/gui/CanvasWidget.hpp
        src/gui/View3DProjection.hpp
        src/gui/View3DWidget.hpp
    )

    add_executable(${PROJECT_NAME} src/main.cpp ${GUI_SOURCES} ${GUI_HEADERS})
    set_target_properties(${PROJECT_NAME} PROPERTIES
        AUTOMOC ON
        OUTPUT_NAME biotsavart_app
    )
    target_include_directories(${PROJECT_NAME} PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${CMAKE_CURRENT_SOURCE_DIR}/src/gui
    )
    target_link_libraries(${PROJECT_NAME} PRIVATE nucleo Qt${QT_VERSION_MAJOR}::Widgets)
    target_compile_options(${PROJECT_NAME} PRIVATE ${FLAGS_GUI})
else()
    message(WARNING "Qt no encontrado: se compilan solo el nucleo y las pruebas")
endif()
