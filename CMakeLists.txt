cmake_minimum_required(VERSION 3.16)
project(MyApp LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(GLFW_DIR "${CMAKE_CURRENT_SOURCE_DIR}/include/GLFW")

if(NOT EXISTS "${GLFW_DIR}/glfw3.lib")
    message(FATAL_ERROR "Could not find include/GLFW/glfw3.lib")
endif()

find_package(OpenGL REQUIRED)

add_executable(main
    main.cpp
    src/glad.c
)

target_include_directories(main PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

target_link_libraries(main PRIVATE
    "${GLFW_DIR}/glfw3.lib"
    OpenGL::GL
    user32
    gdi32
    shell32
)

if(NOT EXISTS "${GLFW_DIR}/glfw3.h")
    message(FATAL_ERROR "Could not find include/GLFW/glfw3.h")
endif()
