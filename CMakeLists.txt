cmake_minimum_required(VERSION 3.15)
project(SimuladorBiotSavart VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/W4 /WX)
else()
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()

# Detectar Qt6 o Qt5 Widgets sin abortar si no esta instalado en entornos solo-nucleo
find_package(Qt6 COMPONENTS Widgets QUIET)
if(NOT Qt6_FOUND)
    find_package(Qt5 COMPONENTS Widgets QUIET)
endif()

# Separar fuentes del nucleo (fisica/geometria/main) de las fuentes de GUI
file(GLOB_RECURSE CORE_SOURCES
    "src/fisica/*.cpp"
    "src/geometria/*.cpp"
)
file(GLOB_RECURSE GUI_SOURCES
    "src/gui/*.cpp"
)

# Target base de consola / nucleo (no requiere Qt)
add_executable(${PROJECT_NAME} "src/main.cpp" ${CORE_SOURCES})
target_include_directories(${PROJECT_NAME} PRIVATE "${CMAKE_SOURCE_DIR}/include")

# Target grafico con Qt Widgets y AUTOMOC cuando Qt este disponible
if(Qt6_FOUND OR Qt5_FOUND)
    add_executable(${PROJECT_NAME}_gui "src/main.cpp" ${CORE_SOURCES} ${GUI_SOURCES})
    set_target_properties(${PROJECT_NAME}_gui PROPERTIES AUTOMOC ON)
    target_include_directories(${PROJECT_NAME}_gui PRIVATE
        "${CMAKE_SOURCE_DIR}/include"
        "${CMAKE_SOURCE_DIR}/src/gui"
    )
    if(Qt6_FOUND)
        target_link_libraries(${PROJECT_NAME}_gui PRIVATE Qt6::Widgets)
    else()
        target_link_libraries(${PROJECT_NAME}_gui PRIVATE Qt5::Widgets)
    endif()
endif()
