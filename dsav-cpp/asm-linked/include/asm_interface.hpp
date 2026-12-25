/**
 * @file asm_interface.hpp
 * @brief The stack from dsav-assembly/stack_viz.asm, as C++ sees it
 */

#pragma once

extern "C" {

/**
 * Push a value onto the stack
 * @param value Value to push
 * @return 1 on success, 0 on overflow (stack full)
 */
int stack_push(int value);

/**
 * Pop a value from the stack
 * @return The value, or 0 when the stack is empty. Since 0 can be a value
 *         too, ask stack_is_empty() first
 */
int stack_pop();

/**
 * Peek at the top value without removing it
 * @return The value, with the same rule for an empty stack
 */
int stack_peek();

/**
 * Check if stack is empty
 * @return 1 if empty, 0 otherwise
 */
int stack_is_empty();

/**
 * Check if stack is full
 * @return 1 if full, 0 otherwise
 */
int stack_is_full();

/**
 * Clear all elements from the stack
 */
void stack_clear();

/**
 * Get pointer to internal stack array
 * @return Pointer to stack data array
 */
int* stack_get_data();

/**
 * Get current top index
 * @return Top index (-1 if empty)
 */
int stack_get_top();

/**
 * Get stack capacity
 * @return Maximum number of elements
 */
int stack_get_capacity();

} // extern "C"
