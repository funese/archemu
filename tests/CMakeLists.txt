cmake_minimum_required(VERSION 3.16)

enable_testing()

# ============================================================================
# Common Test Configuration
# ============================================================================

include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../include)

# Function to add a test executable
function(add_archemu_test TEST_NAME TEST_SOURCES)
    add_executable(${TEST_NAME} ${TEST_SOURCES})
    
    target_include_directories(${TEST_NAME}
        PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/../include
    )
    
    # Link against test libraries and core components
    target_link_libraries(${TEST_NAME}
        PRIVATE
            GTest::gtest
            GTest::gtest_main
            archemu_core
            archemu_riscv
            archemu_app
    )
    
    set_target_properties(${TEST_NAME} PROPERTIES
        CXX_STANDARD 17
        CXX_STANDARD_REQUIRED ON
    )
    
    # Register the test with CTest
    add_test(NAME ${TEST_NAME}
        COMMAND ${TEST_NAME}
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    )
endfunction()

# ============================================================================
# Unit Tests - Foundation Layer
# ============================================================================

add_archemu_test(test_memory
    unit/core/test_memory.cpp
)

add_archemu_test(test_register_file
    unit/core/test_register_file.cpp
)

add_archemu_test(test_cpu_base
    unit/core/test_cpu_base.cpp
)

add_archemu_test(test_instruction
    unit/core/test_instruction.cpp
)

# ============================================================================
# Unit Tests - RISC-V Layer
# ============================================================================

add_archemu_test(test_riscv_decoder
    unit/isas/riscv/test_riscv_decoder.cpp
)

add_archemu_test(test_riscv_executor
    unit/isas/riscv/test_riscv_executor.cpp
)

add_archemu_test(test_riscv_registers
    unit/isas/riscv/test_riscv_registers.cpp
)

add_archemu_test(test_riscv_alu_operations
    unit/isas/riscv/test_riscv_alu_operations.cpp
)

add_archemu_test(test_riscv_load_store
    unit/isas/riscv/test_riscv_load_store.cpp
)

add_archemu_test(test_riscv_control_flow
    unit/isas/riscv/test_riscv_control_flow.cpp
)

# ============================================================================
# Unit Tests - Application Layer
# ============================================================================

add_archemu_test(test_binary_loader
    unit/app/test_binary_loader.cpp
)

add_archemu_test(test_emulator
    unit/app/test_emulator.cpp
)

# ============================================================================
# Unit Tests - Plugin System
# ============================================================================

add_archemu_test(test_plugin_loader
    unit/test_plugin_loader.cpp
)

add_archemu_test(test_plugin_robustness
    unit/test_plugin_robustness.cpp
)

# ============================================================================
# Integration Tests
# ============================================================================

add_archemu_test(integration_simple_programs
    integration/test_simple_programs.cpp
)

add_archemu_test(integration_complex_programs
    integration/test_complex_programs.cpp
)

add_archemu_test(integration_state_consistency
    integration/test_state_consistency.cpp
)

# ============================================================================
# Test Summary Target
# ============================================================================

# Create a custom target to run all tests with verbose output
add_custom_target(run_tests
    COMMAND ${CMAKE_CTEST_COMMAND} --output-on-failure -V
    DEPENDS 
        test_memory
        test_register_file
        test_cpu_base
        test_instruction
        test_riscv_decoder
        test_riscv_executor
        test_riscv_registers
        test_riscv_alu_operations
        test_riscv_load_store
        test_riscv_control_flow
        test_binary_loader
        test_emulator
        test_plugin_loader
        test_plugin_robustness
        integration_simple_programs
        integration_complex_programs
        integration_state_consistency
    COMMENT "Running all tests..."
)

# ============================================================================
# Code Coverage (Optional - requires gcov/lcov)
# ============================================================================

# Option to enable code coverage
option(ENABLE_COVERAGE "Enable code coverage analysis" OFF)

if(ENABLE_COVERAGE AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    message(STATUS "Code coverage enabled")
    
    add_compile_options(--coverage -fprofile-arcs -ftest-coverage)
    link_libraries(--coverage)
    
    add_custom_target(coverage
        COMMAND mkdir -p coverage
        COMMAND lcov --directory . --capture --output-file coverage/coverage.info
        COMMAND lcov --remove coverage/coverage.info '/usr/*' --output-file coverage/coverage.info
        COMMAND genhtml coverage/coverage.info --output-directory coverage/html
        WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
        COMMENT "Generating code coverage report..."
    )
endif()

message(STATUS "Test configuration complete")
message(STATUS "Run tests with: make run_tests")
message(STATUS "Or use: ctest --output-on-failure")
