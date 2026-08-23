cmake_minimum_required(VERSION 3.16)
project(spout-effects CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

if(WIN32)
    add_compile_definitions(RELEASE)
else()
    # The Windows .vcxproj defines RELEASE in its Release configuration;
    # mirror that here. (DEBUG builds: -DCMAKE_BUILD_TYPE=Debug defines DEBUG.)
    add_compile_definitions($<$<CONFIG:Release>:RELEASE>)
    add_compile_definitions($<$<CONFIG:Debug>:DEBUG>)
endif()

find_package(OpenGL REQUIRED)
find_package(glfw3 REQUIRED)
find_package(GLEW REQUIRED)
find_package(glm REQUIRED)
find_package(Freetype REQUIRED)

set(IMGUI_DIR ${CMAKE_CURRENT_SOURCE_DIR}/src/vendor/imgui)
file(GLOB IMGUI_SOURCES
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/imgui_impl_glfw.cpp
    ${IMGUI_DIR}/imgui_impl_opengl3.cpp
)

file(GLOB_RECURSE APP_SOURCES CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp
)

# Windows-only vendors never compile off-Windows.
list(FILTER APP_SOURCES EXCLUDE REGEX ".*/vendor/escapi/.*")
list(FILTER APP_SOURCES EXCLUDE REGEX ".*/vendor/softcam/.*")
list(FILTER APP_SOURCES EXCLUDE REGEX ".*/vendor/tracy/.*")
# imgui is added explicitly above.
list(FILTER APP_SOURCES EXCLUDE REGEX ".*/vendor/imgui/.*")
# The demo translation unit is only needed for ImGui's demo window.
list(FILTER APP_SOURCES EXCLUDE REGEX ".*imgui_demo.*")

add_executable(spout-effects ${APP_SOURCES} ${IMGUI_SOURCES})

target_include_directories(spout-effects PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/src/vendor
    ${IMGUI_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/src/vendor/tracy/public
)

target_link_libraries(spout-effects PRIVATE
    OpenGL::GL
    glfw
    GLEW::GLEW
    glm::glm
    Freetype::Freetype
)
