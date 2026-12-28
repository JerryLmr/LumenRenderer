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

    add_executable(LumenRendererGUI gui/main.cpp gui/RefocusWorker.cpp LightField.cpp Refocusing.cpp)
    target_include_directories(LumenRendererGUI PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")

    target_link_libraries(LumenRendererGUI PRIVATE glfw Threads::Threads)

    add_library(glad STATIC external/glad/src/gl.c)
    target_include_directories(glad PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/external/glad/include"
    )
    set(IMGUI_DIR "${CMAKE_CURRENT_SOURCE_DIR}/external/imgui")

    add_library(imgui STATIC
        "${IMGUI_DIR}/imgui.cpp"
        "${IMGUI_DIR}/imgui_draw.cpp"
        "${IMGUI_DIR}/imgui_tables.cpp"
        "${IMGUI_DIR}/imgui_demo.cpp"
        "${IMGUI_DIR}/imgui_widgets.cpp"
        "${IMGUI_DIR}/backends/imgui_impl_glfw.cpp"
        "${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp"
    )

    target_include_directories(imgui PUBLIC
        "${IMGUI_DIR}"
        "${IMGUI_DIR}/backends"
    )

    target_link_libraries(imgui PUBLIC glfw)

    target_link_libraries(LumenRendererGUI PRIVATE imgui)
    target_link_libraries(LumenRendererGUI PRIVATE glad)
endif()

