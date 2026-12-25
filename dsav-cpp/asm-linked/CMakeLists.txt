# Assembly-Linked Version - C++ Visualization with ARMv8 Assembly Backend
# Requires ARM64 architecture or ARM cross-compiler

cmake_minimum_required(VERSION 3.16)

message(STATUS "Building asm-linked version (ARM backend)")

# ===== Assembly Object Files =====

# Path to assembly directory (one level up from dsav-cpp)
set(ASM_DIR "${CMAKE_SOURCE_DIR}/../dsav-assembly")

# Check if assembly directory exists
if(NOT EXISTS "${ASM_DIR}")
    message(FATAL_ERROR "Assembly directory not found at ${ASM_DIR}")
endif()

# stack_viz.o and the modules it draws with
set(ASM_NAMES theme.o ui.o ansi.o utils.o stack_viz.o)
list(TRANSFORM ASM_NAMES PREPEND "${ASM_DIR}/" OUTPUT_VARIABLE ASM_OBJECTS)

# Custom target to build assembly objects
add_custom_target(asm_objects
    COMMAND make -C ${ASM_DIR} ${ASM_NAMES}
    BYPRODUCTS ${ASM_OBJECTS}
    COMMENT "Building ARMv8 assembly object files"
    VERBATIM
)

# ===== Executable =====

add_executable(dsav-asm-linked
    src/main.cpp
    src/visualizers/asm_stack_visualizer.cpp
)

# Depend on assembly objects being built first
add_dependencies(dsav-asm-linked asm_objects)

# ===== Include Directories =====

target_include_directories(dsav-asm-linked PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/common/include
)

# ===== Link Libraries =====

# Link common library
target_link_libraries(dsav-asm-linked PRIVATE dsav-common)

# Link assembly object files. They hold absolute addresses, so no PIE
target_link_libraries(dsav-asm-linked PRIVATE ${ASM_OBJECTS})
target_link_options(dsav-asm-linked PRIVATE -no-pie)

# Link system libraries (C library functions used by assembly)
target_link_libraries(dsav-asm-linked PRIVATE
    m        # Math library
    c        # C standard library
)

# ===== Compiler Options =====

target_compile_features(dsav-asm-linked PRIVATE cxx_std_17)

target_compile_options(dsav-asm-linked PRIVATE
    -Wall
    -Wextra
    -Wpedantic
    $<$<CONFIG:Debug>:-g -O0>
    $<$<CONFIG:Release>:-O3 -DNDEBUG>
)
