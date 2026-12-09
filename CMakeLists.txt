cmake_minimum_required(VERSION 3.12)

project(LumenRenderer LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Automatically collect C++ source files
file(GLOB SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
)

# Optional: include headers for IDE organization
file(GLOB HEADERS CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.hpp"
)

add_executable(LumenRenderer
    ${SOURCES}
    ${HEADERS}
)

find_package(Threads REQUIRED)

target_link_libraries(LumenRenderer
    PRIVATE Threads::Threads
)

option(LUMEN_BUILD_GUI "Build the GUI application" OFF)

if(LUMEN_BUILD_GUI)
    find_package(glfw3 REQUIRED)

    add_executable(LumenRendererGUI gui/main.cpp)
    target_link_libraries(LumenRendererGUI PRIVATE glfw)

    add_library(glad STATIC external/glad/src/gl.c)

    target_include_directories(glad PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/external/glad/include"
    )

    target_link_libraries(LumenRendererGUI PRIVATE glad)
endif()

