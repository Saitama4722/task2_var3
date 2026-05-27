cmake_minimum_required(VERSION 3.16)
project(ode_solver_app LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Путь к Qt - можно переопределить переменной окружения
if(NOT DEFINED CMAKE_PREFIX_PATH)
    if(MINGW)
        set(CMAKE_PREFIX_PATH "C:/Qt/6.11.1/mingw_64")
    else()
        set(CMAKE_PREFIX_PATH "C:/Qt/6.11.1/msvc2022_64")
    endif()
endif()

find_package(Qt6 REQUIRED COMPONENTS Widgets Charts)

set(SOURCES
    main.cpp
    main_window.cpp
    main_window.h
    chart_widget.cpp
    chart_widget.h
    ode_solver.cpp
    ode_solver.h
    solver_worker.cpp
    solver_worker.h
)

# WIN32 - чтобы не было консольного окна
add_executable(ode_solver_app WIN32 ${SOURCES})

target_link_libraries(ode_solver_app PRIVATE
    Qt6::Widgets
    Qt6::Charts
)

# Помещаем итоговый .exe в корень проекта
set_target_properties(ode_solver_app PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY         "${CMAKE_SOURCE_DIR}"
    RUNTIME_OUTPUT_DIRECTORY_DEBUG   "${CMAKE_SOURCE_DIR}"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_SOURCE_DIR}"
)
