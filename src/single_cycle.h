/*
 * Single-Cycle Processor Simulator
 * Executes one instruction per cycle
 */

#ifndef SINGLE_CYCLE_H
#define SINGLE_CYCLE_H

#include "isa.h"
#include <stdint.h>
#include <stdbool.h>

#define NUM_REGISTERS 16
#define MEMORY_SIZE 256
#define MAX_INSTRUCTIONS 256

// Processor state
typedef struct {
    uint16_t registers[NUM_REGISTERS];   // General purpose registers
    uint8_t memory[MEMORY_SIZE];         // Data memory
    uint8_t sensor_input[16];            // Sensor interface (16 sensors)
    uint8_t actuator_output[16];         // Actuator interface (16 actuators)
    uint16_t instruction_memory[MAX_INSTRUCTIONS];  // Program memory
    uint16_t pc;                         // Program counter
    uint32_t cycle_count;                // Total cycles executed
    uint32_t instr_count;                // Total instructions executed
    bool halted;                         // Execution halted flag
} SingleCycleCore;

// Function prototypes
void init_single_cycle(SingleCycleCore* core);
void load_program(SingleCycleCore* core, uint16_t* program, int size);
void execute_single_cycle(SingleCycleCore* core);
void run_single_cycle(SingleCycleCore* core, int max_cycles);
void print_state(SingleCycleCore* core);
void print_statistics(SingleCycleCore* core);

#endif // SINGLE_CYCLE_H
