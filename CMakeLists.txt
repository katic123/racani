cmake_minimum_required(VERSION 3.16)
project(triangle C CXX)

set(CMAKE_CXX_STANDARD 17)

find_package(OpenGL REQUIRED)

# Use the system GLFW if there is one (Linux), otherwise download and build it (Windows)
find_package(glfw3 3.3 QUIET)
if(NOT glfw3_FOUND)
    include(FetchContent)
    set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(glfw
        URL https://github.com/glfw/glfw/archive/refs/tags/3.4.tar.gz)
    FetchContent_MakeAvailable(glfw)
endif()

add_executable(triangle main.cpp glad/src/glad.c)
target_include_directories(triangle PRIVATE glad/include)
target_compile_definitions(triangle PRIVATE SHADER_DIR="${CMAKE_SOURCE_DIR}/shaders")
target_link_libraries(triangle PRIVATE glfw OpenGL::GL ${CMAKE_DL_LIBS})
