cmake_minimum_required(VERSION 3.20)

project(MyFrame
    VERSION 0.1.0
    DESCRIPTION "Lightweight Windows performance monitoring overlay"
    LANGUAGES C CXX
)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

if(NOT WIN32)
    message(FATAL_ERROR "MyFrame currently targets Windows 10 and Windows 11 only.")
endif()

add_executable(MyFrame WIN32
    src/main.c
    src/metrics.c
    src/sensor_bridge.c
    src/fps.c
    src/adapters.cpp
    src/render.cpp
)

set_target_properties(MyFrame PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}"
    RUNTIME_OUTPUT_DIRECTORY_DEBUG "${PROJECT_BINARY_DIR}"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${PROJECT_BINARY_DIR}"
    RUNTIME_OUTPUT_DIRECTORY_RELWITHDEBINFO "${PROJECT_BINARY_DIR}"
    RUNTIME_OUTPUT_DIRECTORY_MINSIZEREL "${PROJECT_BINARY_DIR}"
)

target_include_directories(MyFrame PRIVATE "${PROJECT_SOURCE_DIR}/include")

target_compile_definitions(MyFrame PRIVATE
    UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX _WIN32_WINNT=0x0A00
)

if(MSVC)
    target_compile_options(MyFrame PRIVATE /W4 /permissive-)
else()
    target_compile_options(MyFrame PRIVATE -Wall -Wextra -Wpedantic)
    # MinGW: wWinMain entry point, and no MSYS2 DLLs needed at runtime
    target_link_options(MyFrame PRIVATE -municode -static)
endif()

target_link_libraries(MyFrame PRIVATE d2d1 dwrite dxgi advapi32 user32 gdi32)

install(TARGETS MyFrame RUNTIME DESTINATION .)

find_program(DOTNET_EXECUTABLE dotnet REQUIRED)
set(SENSOR_HELPER_PROJECT "${PROJECT_SOURCE_DIR}/sensor-helper/MyFrame.SensorHelper.csproj")
set(SENSOR_HELPER_OUTPUT "${PROJECT_BINARY_DIR}/sensor-helper")
set(SENSOR_HELPER_EXE "${SENSOR_HELPER_OUTPUT}/MyFrame.SensorHelper.exe")

add_custom_command(
    OUTPUT "${SENSOR_HELPER_EXE}"
    COMMAND "${DOTNET_EXECUTABLE}" publish "${SENSOR_HELPER_PROJECT}"
        --configuration "$<CONFIG>"
        --runtime win-x64
        --self-contained true
        --output "${SENSOR_HELPER_OUTPUT}"
        -p:PublishSingleFile=true
        -p:IncludeNativeLibrariesForSelfExtract=true
        -p:DebugType=None
        -p:DebugSymbols=false
    DEPENDS
        "${SENSOR_HELPER_PROJECT}"
        "${PROJECT_SOURCE_DIR}/sensor-helper/Program.cs"
    VERBATIM
)
add_custom_target(MyFrameSensorHelper DEPENDS "${SENSOR_HELPER_EXE}")
add_dependencies(MyFrame MyFrameSensorHelper)
