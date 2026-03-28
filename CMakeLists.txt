cmake_minimum_required(VERSION 3.16)
project(Eris CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ─────────────────────────────────────────────────────────────────────────────
#  Core compiler library  (lexer + parser + stdlib + glib/gwlib)
#  semantics.hpp is header-only so it does not need its own source file here;
#  it is included transitively via ide.cpp → ide.hpp → semantics.hpp.
# ─────────────────────────────────────────────────────────────────────────────
add_library(ErisCore STATIC
        src/lexer.cpp
        src/parser.cpp
        src/stdlib.cpp
        src/glib.cpp
        src/gwlib.cpp
)
target_include_directories(ErisCore PUBLIC src)

# ─────────────────────────────────────────────────────────────────────────────
#  CLI compiler  (eris)
# ─────────────────────────────────────────────────────────────────────────────
add_executable(eris src/main.cpp)
target_link_libraries(eris PRIVATE ErisCore)

# ─────────────────────────────────────────────────────────────────────────────
#  IDE  (eris-ide)
# ─────────────────────────────────────────────────────────────────────────────
find_package(glfw3  REQUIRED)
find_package(OpenGL REQUIRED)

# ImGui source files — all live under editor/vendor/imgui/
set(IMGUI_DIR ${CMAKE_SOURCE_DIR}/editor/vendor/)

add_executable(eris-ide
        editor/main_ide.cpp
        editor/ide.cpp

        # Core ImGui
        ${IMGUI_DIR}/imgui.cpp
        ${IMGUI_DIR}/imgui_draw.cpp
        ${IMGUI_DIR}/imgui_widgets.cpp
        ${IMGUI_DIR}/imgui_tables.cpp

        # Platform / renderer backends
        ${IMGUI_DIR}/backends/imgui_impl_glfw.cpp
        ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp

        # ImGuiColorTextEdit
        editor/vendor/TextEditor.cpp
)

target_include_directories(eris-ide PRIVATE
        src                          # lexer.hpp, parser.hpp, semantics.hpp
        editor                       # ide.hpp
        editor/vendor                # TextEditor.h
        ${IMGUI_DIR}                 # imgui.h
        ${IMGUI_DIR}/backends        # imgui_impl_*.h
)

target_link_libraries(eris-ide PRIVATE
        ErisCore
        glfw
        OpenGL::GL
)

# Silence a noisy warning from TextEditor / older ImGui on MSVC
if (MSVC)
    target_compile_options(eris-ide PRIVATE /W3 /wd4996)
else()
    target_compile_options(eris-ide PRIVATE -Wall -Wno-unused-parameter)
endif()