/*
 * Single-Cycle Simulator Implementation
 * All stages execute in one cycle
 */

#include "single_cycle.h"
#include <stdio.h>
#include <string.h>

// Initialize processor state
void init_single_cycle(SingleCycleCore* core) {
    memset(core->registers, 0, sizeof(core->registers));
    memset(core->memory, 0, sizeof(core->memory));
    memset(core->sensor_input, 0, sizeof(core->sensor_input));
    memset(core->actuator_output, 0, sizeof(core->actuator_output));
    memset(core->instruction_memory, 0, sizeof(core->instruction_memory));
    core->pc = 0;
    core->cycle_count = 0;
    core->instr_count = 0;
    core->halted = false;
}

// Load program into instruction memory
void load_program(SingleCycleCore* core, uint16_t* program, int size) {
    for (int i = 0; i < size && i < MAX_INSTRUCTIONS; i++) {
        core->instruction_memory[i] = program[i];
    }
}

// Execute one instruction (all 5 stages in one cycle)
void execute_single_cycle(SingleCycleCore* core) {
    if (core->halted || core->pc >= MAX_INSTRUCTIONS) {
        core->halted = true;
        return;
    }
    
    // STAGE 1: Instruction Fetch (IF)
    uint16_t raw_instr = core->instruction_memory[core->pc];
    
    // Check for program end (NOP or zero instruction)
    if (raw_instr == 0xF000 || raw_instr == 0x0000) {
        core->halted = true;
        return;
    }
    
    // STAGE 2: Instruction Decode (ID)
    Instruction instr = decode_instruction(raw_instr);
    
    // STAGE 3: Execute (EX)
    uint16_t alu_result = 0;
    bool branch_taken = false;
    
    // STAGE 4: Memory Access (MEM)
    uint16_t mem_data = 0;
    
    // STAGE 5: Write Back (WB)
    bool write_register = false;
    uint16_t write_data = 0;
    uint8_t write_reg = 0;
    
    // Execute based on opcode
    switch (instr.opcode) {
        case OP_READSENS:
            // Read from sensor interface
            mem_data = core->sensor_input[instr.imm & 0xF];
            write_register = true;
            write_data = mem_data;
            write_reg = instr.rd;
            break;
            
        case OP_WRTACT:
            // Write to actuator interface
            core->actuator_output[instr.imm & 0xF] = core->registers[instr.rd] & 0xFF;
            break;
            
        case OP_SETTHR:
            // Load immediate value
            write_register = true;
            write_data = sign_extend_8bit(instr.imm);
            write_reg = instr.rd;
            break;
            
        case OP_CMPTHR:
            // Compare: Rs < Rt
            alu_result = (core->registers[instr.rs] < core->registers[instr.rt]) ? 1 : 0;
            write_register = true;
            write_data = alu_result;
            write_reg = instr.rd;
            break;
            
        case OP_ADD:
            // Addition
            alu_result = core->registers[instr.rs] + core->registers[instr.rt];
            write_register = true;
            write_data = alu_result;
            write_reg = instr.rd;
            break;
            
        case OP_SUB:
            // Subtraction
            alu_result = core->registers[instr.rs] - core->registers[instr.rt];
            write_register = true;
            write_data = alu_result;
            write_reg = instr.rd;
            break;
            
        case OP_BZ:
            // Branch if zero
            if (core->registers[instr.rd] == 0) {
                int8_t offset = sign_extend_8bit(instr.imm);
                core->pc = core->pc + 1 + offset;
                branch_taken = true;
            }
            break;
            
        case OP_NOP:
            // No operation
            break;
            
        default:
            printf("Unknown opcode: 0x%X at PC=%d\n", instr.opcode, core->pc);
            core->halted = true;
            return;
    }
    
    // Write back to register file
    if (write_register) {
        core->registers[write_reg] = write_data;
    }
    
    // Update program counter
    if (!branch_taken) {
        core->pc++;
    }
    
    core->cycle_count++;
    core->instr_count++;
}

// Run simulator for max_cycles or until halt
void run_single_cycle(SingleCycleCore* core, int max_cycles) {
    printf("\n=== Starting Single-Cycle Execution ===\n");
    
    while (!core->halted && core->cycle_count < max_cycles) {
        execute_single_cycle(core);
    }
    
    printf("\n=== Execution Complete ===\n");
}

// Print processor state
void print_state(SingleCycleCore* core) {
    printf("\n--- Processor State ---\n");
    printf("PC: %d\n", core->pc);
    printf("Cycles: %d\n", core->cycle_count);
    
    printf("\nRegisters:\n");
    for (int i = 0; i < NUM_REGISTERS; i++) {
        if (core->registers[i] != 0) {
            printf("  R%d: %d (0x%04X)\n", i, (int16_t)core->registers[i], core->registers[i]);
        }
    }
    
    printf("\nActuator Outputs:\n");
    for (int i = 0; i < 16; i++) {
        if (core->actuator_output[i] != 0) {
            printf("  Actuator[%d]: %d\n", i, core->actuator_output[i]);
        }
    }
}

// Print performance statistics
void print_statistics(SingleCycleCore* core) {
    printf("\n=== Performance Statistics ===\n");
    printf("Total Cycles:       %d\n", core->cycle_count);
    printf("Instructions:       %d\n", core->instr_count);
    
    if (core->instr_count > 0) {
        float cpi = (float)core->cycle_count / core->instr_count;
        printf("CPI:                %.2f\n", cpi);
    }
}
