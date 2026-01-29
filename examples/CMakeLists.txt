cmake_minimum_required(VERSION 3.16)

# ============================================================================
# Example Programs (Optional)
# ============================================================================
# These are RISC-V assembly programs compiled to raw binaries
# They are used for integration testing and demonstration

# Enable ASM language for RISC-V compilation
enable_language(ASM)

# RISC-V toolchain configuration
# Adjust these based on your RISC-V toolchain installation
set(RISCV_TOOLCHAIN_PREFIX "riscv64-unknown-elf" CACHE STRING 
    "Prefix for RISC-V toolchain (e.g., riscv64-unknown-elf-)")

# Check if RISC-V toolchain is available
find_program(RISCV_GCC 
    NAMES ${RISCV_TOOLCHAIN_PREFIX}-gcc
    DOC "RISC-V GCC compiler"
)

if(RISCV_GCC)
    message(STATUS "RISC-V toolchain found: ${RISCV_GCC}")
    
    # Function to compile a RISC-V assembly file to binary
    function(add_riscv_binary TARGET_NAME SOURCE_FILE OUTPUT_NAME)
        get_filename_component(BASE_NAME ${SOURCE_FILE} NAME_WE)
        set(OUTPUT_PATH ${CMAKE_CURRENT_BINARY_DIR}/${OUTPUT_NAME}.bin)
        
        add_custom_command(
            OUTPUT ${OUTPUT_PATH}
            COMMAND ${RISCV_TOOLCHAIN_PREFIX}-gcc
                -march=rv32i
                -mabi=ilp32
                -nostdlib
                -T ${CMAKE_CURRENT_SOURCE_DIR}/link.ld
                ${CMAKE_CURRENT_SOURCE_DIR}/${SOURCE_FILE}
                -o ${CMAKE_CURRENT_BINARY_DIR}/${BASE_NAME}.elf
            COMMAND ${RISCV_TOOLCHAIN_PREFIX}-objcopy
                -O binary
                ${CMAKE_CURRENT_BINARY_DIR}/${BASE_NAME}.elf
                ${OUTPUT_PATH}
            DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/${SOURCE_FILE}
            COMMENT "Building RISC-V binary: ${OUTPUT_NAME}"
        )
        
        add_custom_target(${TARGET_NAME} ALL DEPENDS ${OUTPUT_PATH})
        
        # Install the binary
        install(FILES ${OUTPUT_PATH}
            DESTINATION share/archemu/examples
            RENAME ${OUTPUT_NAME}.bin
        )
    endfunction()
    
    # Example programs
    add_riscv_binary(example_hello_world 
        hello_world.s 
        hello_world
    )
    
    add_riscv_binary(example_factorial 
        factorial.s 
        factorial
    )
    
    add_riscv_binary(example_fibonacci 
        fibonacci.s 
        fibonacci
    )
    
    message(STATUS "Example programs will be compiled")
else()
    message(WARNING "RISC-V toolchain not found. Example programs will not be compiled.")
    message(WARNING "Install with: https://github.com/riscv-collab/riscv-gnu-toolchain")
    message(WARNING "Or set RISCV_TOOLCHAIN_PREFIX to point to your installation")
endif()
