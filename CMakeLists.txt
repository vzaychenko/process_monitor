cmake_minimum_required(VERSION 4.0)

project(ProcessMonitor LANGUAGES CXX RC)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Always Unicode
add_definitions(-DUNICODE -D_UNICODE)

# Sources
set(SRC
    src/main.cpp
    src/AppWindow.cpp
    src/Logger.cpp
    src/ErrorUtil.cpp
    src/MemoryGraph.cpp
    src/ProcessEnumerator.cpp
    res/resource.rc
)

add_executable(ProcessMonitor WIN32 ${SRC})

# Include directories
target_include_directories(ProcessMonitor PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

# Libraries
target_link_libraries(ProcessMonitor PRIVATE Gdiplus Comctl32 Psapi)

# Warnings
#if(MSVC)
#    target_compile_options(ProcessMonitor PRIVATE /W4 /permissive- /DWIN32_LEAN_AND_MEAN)
#endif()