cmake_minimum_required(VERSION 3.20)

project(MyFrame
    VERSION 0.1.0
    DESCRIPTION "Lightweight Windows performance monitoring overlay"
    LANGUAGES C
)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

if(NOT WIN32)
    message(FATAL_ERROR "MyFrame currently targets Windows 10 and Windows 11 only.")
endif()

add_executable(MyFrame WIN32 src/main.c)

target_include_directories(MyFrame PRIVATE "${PROJECT_SOURCE_DIR}/include")

target_compile_definitions(MyFrame PRIVATE
    UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX _WIN32_WINNT=0x0A00
)

if(MSVC)
    target_compile_options(MyFrame PRIVATE /W4 /permissive-)
else()
    target_compile_options(MyFrame PRIVATE -Wall -Wextra -Wpedantic)
endif()

target_link_libraries(MyFrame PRIVATE d2d1 dwrite dxgi user32 gdi32)

install(TARGETS MyFrame RUNTIME DESTINATION .)
