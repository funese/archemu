cmake_minimum_required(VERSION 3.16)

# ============================================================================
# Core Library - Foundation Layer (Static Library)
# ============================================================================
# The core is built as a static library so it can be linked into both
# the main executable and ISA plugins

add_library(archemu_core STATIC
    core/memory.cpp
    core/register_file.cpp
    core/cpu_base.cpp
    core/instruction.cpp
    core/types.cpp
)

target_include_directories(archemu_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/../include
)

set_target_properties(archemu_core PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    POSITION_INDEPENDENT_CODE ON
)

# ============================================================================
# ISA Plugin Directory
# ============================================================================

set(ISA_PLUGINS_DIR "${CMAKE_CURRENT_BINARY_DIR}/plugins")
file(MAKE_DIRECTORY "${ISA_PLUGINS_DIR}")

# ============================================================================
# RISC-V ISA Plugin (Shared Library)
# ============================================================================
# RISC-V is built as a shared library that can be loaded dynamically at runtime
# The main application discovers and loads ISA plugins from the plugins directory

add_library(archemu_riscv_plugin SHARED
    isas/riscv/riscv_definition.cpp
    isas/riscv/riscv_decoder.cpp
    isas/riscv/riscv_executor.cpp
    isas/riscv/riscv_cpu.cpp
    isas/riscv/registers/riscv_registers.cpp
    isas/riscv/instructions/riscv_instructions.cpp
    isas/riscv/riscv_plugin_export.cpp
)

target_include_directories(archemu_riscv_plugin
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/../include
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/../include/isas/riscv
)

target_link_libraries(archemu_riscv_plugin
    PUBLIC
        archemu_core
)

set_target_properties(archemu_riscv_plugin PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    LIBRARY_OUTPUT_DIRECTORY "${ISA_PLUGINS_DIR}"
    PREFIX "libarchemu_"
    SUFFIX ".plugin${CMAKE_SHARED_LIBRARY_SUFFIX}"
    POSITION_INDEPENDENT_CODE ON
    VERSION 1.0.0
)

# ============================================================================
# Plugin Installation
# ============================================================================

install(TARGETS archemu_riscv_plugin
    LIBRARY DESTINATION lib/archemu/plugins
    RUNTIME DESTINATION lib/archemu/plugins
)

# ============================================================================
# Application Layer - Emulator Orchestration
# ============================================================================

add_library(archemu_app STATIC
    app/emulator.cpp
    app/binary_loader.cpp
    app/emulator_state.cpp
    app/observer.cpp
    app/plugin_loader.cpp
)

target_include_directories(archemu_app
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/../include
)

target_link_libraries(archemu_app
    PUBLIC
        archemu_core
    PRIVATE
        ${CMAKE_DL_LIBS}
)

set_target_properties(archemu_app PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    POSITION_INDEPENDENT_CODE ON
)

# ============================================================================
# Presentation Layer - Terminal UI
# ============================================================================

add_library(archemu_ui STATIC
    ui/ui_manager.cpp
    ui/components/register_display.cpp
    ui/components/memory_viewer.cpp
    ui/components/control_panel.cpp
    ui/components/status_bar.cpp
    ui/layout/main_layout.cpp
    ui/event/input_handler.cpp
)

target_include_directories(archemu_ui
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/../include
)

target_link_libraries(archemu_ui
    PUBLIC
        ftxui::screen
        ftxui::dom
        ftxui::component
        archemu_app
    PRIVATE
        archemu_core
)

set_target_properties(archemu_ui PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    POSITION_INDEPENDENT_CODE ON
)

# ============================================================================
# Main Executable
# ============================================================================

add_executable(archemu
    main.cpp
)

target_link_libraries(archemu
    PRIVATE
        archemu_core
        archemu_app
        archemu_ui
        ftxui::screen
        ftxui::dom
        ftxui::component
        ${CMAKE_DL_LIBS}
)

set_target_properties(archemu PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    OUTPUT_NAME archemu
)

# Copy plugin directory to build directory
add_custom_command(TARGET archemu POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${ISA_PLUGINS_DIR}"
        "$<TARGET_FILE_DIR:archemu>/plugins"
    COMMENT "Copying ISA plugins to build directory"
)

# Add platform-specific properties
if(UNIX AND NOT APPLE)
    # Linux
    target_link_options(archemu PRIVATE -Wl,--as-needed)
    set_target_properties(archemu PROPERTIES
        INSTALL_RPATH "\$ORIGIN/../lib:\$ORIGIN"
    )
elseif(APPLE)
    # macOS
    set_target_properties(archemu PROPERTIES
        MACOSX_RPATH ON
        INSTALL_RPATH "@executable_path/../lib:@executable_path"
    )
elseif(WIN32)
    # Windows - ensure proper subsystem
    set_target_properties(archemu PROPERTIES
        WIN32_EXECUTABLE OFF
    )
endif()

# ============================================================================
# Install Rules
# ============================================================================

install(TARGETS archemu
    RUNTIME DESTINATION bin
)

install(TARGETS archemu_core
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
)

# Install all ISA plugin libraries
install(DIRECTORY "${ISA_PLUGINS_DIR}/"
    DESTINATION lib/archemu/plugins
    FILES_MATCHING PATTERN "*.plugin*"
)
