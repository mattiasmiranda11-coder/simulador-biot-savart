cmake_minimum_required(VERSION 3.15)
project(SimuladorBiotSavart VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# Advertencias estrictas para el nucleo; la interfaz va sin -Werror (los headers de Qt generan avisos)
if(MSVC)
    set(FLAGS_ESTRICTOS /W4 /WX)
    set(FLAGS_GUI /W4)
else()
    set(FLAGS_ESTRICTOS -Wall -Wextra -Wpedantic -Werror)
    set(FLAGS_GUI -Wall -Wextra)
endif()

include_directories(${CMAKE_SOURCE_DIR}/include)

# Nucleo sin Qt: geometria, fisica y logica de la interfaz
file(GLOB_RECURSE CORE_SOURCES CONFIGURE_DEPENDS
     src/geometria/*.cpp src/fisica/*.cpp src/logica/*.cpp)
add_library(nucleo STATIC ${CORE_SOURCES})
target_compile_options(nucleo PRIVATE ${FLAGS_ESTRICTOS})

# Pruebas
enable_testing()

if(EXISTS ${CMAKE_SOURCE_DIR}/tests/test_espira.cpp)
    add_executable(test_fisica tests/test_espira.cpp)
    target_include_directories(test_fisica PRIVATE ${CMAKE_SOURCE_DIR}/include/geometria)
    target_link_libraries(test_fisica PRIVATE nucleo)
    target_compile_options(test_fisica PRIVATE ${FLAGS_ESTRICTOS})
    add_test(NAME test_fisica COMMAND test_fisica)
endif()

if(EXISTS ${CMAKE_SOURCE_DIR}/tests/test_logica_interfaz.cpp)
    add_executable(test_interfaz tests/test_logica_interfaz.cpp)
    target_link_libraries(test_interfaz PRIVATE nucleo)
    target_compile_options(test_interfaz PRIVATE ${FLAGS_ESTRICTOS})
    add_test(NAME test_interfaz COMMAND test_interfaz)
endif()

# Interfaz Qt Widgets (Qt 5 o Qt 6). Sin Qt se compilan solo el nucleo y las pruebas.
find_package(QT NAMES Qt6 Qt5 COMPONENTS Widgets)

if(QT_FOUND)
    find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)
    set(CMAKE_AUTOMOC ON)

    file(GLOB GUI_SOURCES CONFIGURE_DEPENDS src/gui/*.cpp)
    # Los headers con Q_OBJECT deben estar en la lista para que AUTOMOC los procese
    file(GLOB GUI_HEADERS CONFIGURE_DEPENDS include/gui/*.hpp src/gui/*.hpp)

    add_executable(${PROJECT_NAME} src/main.cpp ${GUI_SOURCES} ${GUI_HEADERS})
    set_target_properties(${PROJECT_NAME} PROPERTIES OUTPUT_NAME biotsavart_app)
    target_link_libraries(${PROJECT_NAME} PRIVATE nucleo Qt${QT_VERSION_MAJOR}::Widgets)
    target_compile_options(${PROJECT_NAME} PRIVATE ${FLAGS_GUI})
else()
    message(WARNING "Qt no encontrado: se compilan solo el nucleo y las pruebas")
endif()
