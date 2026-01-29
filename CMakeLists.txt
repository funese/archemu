cmake_minimum_required(VERSION 3.16)
project(archemu
    VERSION 1.0.0
    DESCRIPTION "Architecture Emulator - A lightweight RISC-V RV32I processor emulator with interactive terminal UI"
    LANGUAGES CXX
)

# ============================================================================
# Project Configuration
# ============================================================================

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Set default build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Plugin support (for dynamic ISA loading)
set(ARCHEMU_PLUGIN_DIR "${CMAKE_INSTALL_PREFIX}/lib/archemu/plugins" 
    CACHE PATH "Directory for ISA plugins")
set(ARCHEMU_ENABLE_PLUGINS ON CACHE BOOL "Enable dynamic ISA plugin loading")
set(CMAKE_INSTALL_RPATH "${CMAKE_INSTALL_PREFIX}/lib")
set(CMAKE_BUILD_RPATH "${CMAKE_CURRENT_BINARY_DIR}/lib")

# Compiler flags for warnings
if(MSVC)
    add_compile_options(/W4 /WX)
else()
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
    # Additional warnings for clang
    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        add_compile_options(-Wno-deprecated-declarations)
    endif()
endif()

# ============================================================================
# Dependencies
# ============================================================================

# Find packages
find_package(Git QUIET)

# ftxui for Terminal UI
find_package(ftxui QUIET)
if(NOT ftxui_FOUND)
    message(STATUS "ftxui not found. Will be fetched from GitHub")
    include(FetchContent)
    
    FetchContent_Declare(ftxui
        GIT_REPOSITORY https://github.com/ArthurSonzogni/ftxui
        GIT_TAG v5.0.0
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(ftxui)
endif()

# Google Test for unit testing
find_package(GTest QUIET)
if(NOT GTest_FOUND)
    message(STATUS "GTest not found. Will be fetched from GitHub")
    include(FetchContent)
    
    FetchContent_Declare(googletest
        GIT_REPOSITORY https://github.com/google/googletest
        GIT_TAG v1.13.0
        GIT_SHALLOW TRUE
    )
    
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
endif()

# ============================================================================
# Project Structure
# ============================================================================

# Main include directory
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)

# ============================================================================
# Build Targets
# ============================================================================

# Add source subdirectory (contains main executable and core library)
add_subdirectory(src)

# Add tests if testing is enabled
if(CMAKE_PROJECT_NAME STREQUAL PROJECT_NAME)
    enable_testing()
    add_subdirectory(tests)
endif()

# ============================================================================
# Installation (Optional)
# ============================================================================

install(TARGETS archemu
    RUNTIME DESTINATION bin
)

install(DIRECTORY include/
    DESTINATION include
)

# ============================================================================
# Summary
# ============================================================================

message(STATUS "")
message(STATUS "=== Architecture Emulator Build Configuration ===")
message(STATUS "Build Type: ${CMAKE_BUILD_TYPE}")
message(STATUS "C++ Standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "C++ Compiler: ${CMAKE_CXX_COMPILER}")
message(STATUS "Plugin Support: ${ARCHEMU_ENABLE_PLUGINS}")
message(STATUS "Plugin Directory: ${ARCHEMU_PLUGIN_DIR}")
message(STATUS "")
message(STATUS "Main target: archemu")
message(STATUS "ISA Plugins: archemu_riscv_plugin (and others)")
message(STATUS "Test target: archemu_tests")
message(STATUS "")
message(STATUS "Plugin Loading: Dynamic (runtime)")
message(STATUS "ISAs are loaded as .so/.dll/.dylib files at runtime")
message(STATUS "")
