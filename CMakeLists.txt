cmake_minimum_required(VERSION 3.16)
project(far2l_theme_gen VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(BUILD_GUI "Build the wxWidgets desktop GUI application" ON)
option(BUILD_CLI "Build the headless CLI generator and self-test tool" ON)

# Shared core library (zero GUI dependencies)
add_library(far2l_theme_core STATIC
    src/color_science.cpp
    src/color_science.hpp
    src/far2l_theme_engine.cpp
    src/far2l_theme_engine.hpp
    src/presets.cpp
    src/presets.hpp
)

target_include_directories(far2l_theme_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)

if(MSVC)
    target_compile_options(far2l_theme_core PRIVATE /W4 /utf-8)
else()
    target_compile_options(far2l_theme_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Optional headless CLI generator & color-science verification tool
if(BUILD_CLI)
    add_executable(far2l_theme_cli src/cli_main.cpp)
    target_link_libraries(far2l_theme_cli PRIVATE far2l_theme_core)
    if(MSVC)
        target_compile_options(far2l_theme_cli PRIVATE /W4 /utf-8)
    else()
        target_compile_options(far2l_theme_cli PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endif()

# Native wxWidgets desktop application
if(BUILD_GUI)
    find_package(wxWidgets REQUIRED COMPONENTS core base adv)
    include(${wxWidgets_USE_FILE})

    add_executable(far2l_theme_gen WIN32 MACOSX_BUNDLE
        src/main.cpp
        src/main_frame.cpp
        src/main_frame.hpp
        src/preview_canvas.cpp
        src/preview_canvas.hpp
        src/inspector_dialog.cpp
        src/inspector_dialog.hpp
    )

    target_link_libraries(far2l_theme_gen PRIVATE far2l_theme_core ${wxWidgets_LIBRARIES})

    if(MSVC)
        target_compile_options(far2l_theme_gen PRIVATE /W4 /utf-8)
    else()
        target_compile_options(far2l_theme_gen PRIVATE -Wall -Wextra -Wpedantic)
    endif()

    if(APPLE)
        set_target_properties(far2l_theme_gen PROPERTIES
            MACOSX_BUNDLE_BUNDLE_NAME "far2l Theme Generator"
            MACOSX_BUNDLE_GUI_IDENTIFIER "org.far2l.theme-generator"
            MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
            MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
        )
    endif()

    install(TARGETS far2l_theme_gen
        RUNTIME DESTINATION bin
        BUNDLE DESTINATION .
    )
endif()

if(BUILD_CLI)
    install(TARGETS far2l_theme_cli RUNTIME DESTINATION bin)
endif()
