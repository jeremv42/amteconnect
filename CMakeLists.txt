cmake_minimum_required(VERSION 3.15)
project(amteconnect CXX)

# Enforce 32-bit — DAOC is a 32-bit process, memory addresses are hardcoded
if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR
        "Must be configured as 32-bit.\n"
        "Run:  cmake -B build -A Win32")
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(launcher
    src/main.cpp
    src/MemoryPatch.cpp
)

target_link_libraries(launcher PRIVATE Ws2_32)

# MSVC: static runtime so the exe runs without the MSVC redistributable
if(MSVC)
    set_property(TARGET launcher PROPERTY
        MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()
