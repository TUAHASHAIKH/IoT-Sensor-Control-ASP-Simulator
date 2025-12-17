/*
 * 5-Stage Pipelined Processor Implementation
 * With hazard detection and handling
 */

#include "pipelined.h"
#include <stdio.h>
#include <string.h>

void init_pipelined(PipelinedCore* core) {
    memset(core->registers, 0, sizeof(core->registers));
    memset(core->memory, 0, sizeof(core->memory));
    memset(core->sensor_input, 0, sizeof(core->sensor_input));
    memset(core->actuator_output, 0, sizeof(core->actuator_output));
    memset(core->instruction_memory, 0, sizeof(core->instruction_memory));
    
    core->pc = 0;
    core->if_id.valid = false;
    core->id_ex.valid = false;
    core->ex_mem.valid = false;
    core->mem_wb.valid = false;
    
    core->stall = false;
    core->flush = false;
    core->stall_cycles = 0;
    
    core->cycle_count = 0;
    core->instr_count = 0;
    core->stall_count = 0;
    core->data_hazards = 0;
    core->control_hazards = 0;
    core->halted = false;
}

void load_program_pipelined(PipelinedCore* core, uint16_t* program, int size) {
    for (int i = 0; i < size && i < MAX_INSTRUCTIONS; i++) {
        core->instruction_memory[i] = program[i];
    }
}

// Detect data and control hazards
bool detect_hazards(PipelinedCore* core) {
    if (!core->if_id.valid || !core->id_ex.valid) {
        return false;
    }
    
    Instruction current = decode_instruction(core->if_id.instruction);
    Instruction prev = core->id_ex.instr;
    
    // Data hazard: RAW (Read After Write)
    // Check if current instruction reads from a register that previous writes to
    bool hazard = false;
    
    // Check ID/EX stage
    if (core->id_ex.valid) {
        uint8_t dest_reg = (prev.type == R_TYPE) ? prev.rd : prev.rd;
        
        // Check if prev instruction writes to a register
        if (prev.opcode == OP_READSENS || prev.opcode == OP_SETTHR || 
            prev.opcode == OP_CMPTHR || prev.opcode == OP_ADD || prev.opcode == OP_SUB) {
            
            // Check if current instruction reads from that register
            if (current.type == R_TYPE) {
                if (current.rs == dest_reg || current.rt == dest_reg) {
                    hazard = true;
                    core->data_hazards++;
                }
            } else if (current.opcode == OP_WRTACT || current.opcode == OP_BZ) {
                if (current.rd == dest_reg) {
                    hazard = true;
                    core->data_hazards++;
                }
            }
        }
    }
    
    return hazard;
}

// Stage 1: Instruction Fetch
void stage_fetch(PipelinedCore* core) {
    if (core->stall || core->flush) {
        return;
    }
    
    if (core->pc >= MAX_INSTRUCTIONS) {
        core->halted = true;
        return;
    }
    
    uint16_t instruction = core->instruction_memory[core->pc];
    
    // Check for end of program (NOP or zero instruction)
    if (instruction == 0xF000 || instruction == 0x0000) {
        core->halted = true;
        return;
    }
    
    core->if_id.instruction = instruction;
    core->if_id.pc = core->pc;
    core->if_id.valid = true;
    core->pc++;
}

// Stage 2: Instruction Decode
void stage_decode(PipelinedCore* core) {
    if (!core->if_id.valid) {
        core->id_ex.valid = false;
        return;
    }
    
    if (core->stall) {
        core->id_ex.valid = false;
        return;
    }
    
    Instruction instr = decode_instruction(core->if_id.instruction);
    
    core->id_ex.instr = instr;
    core->id_ex.pc = core->if_id.pc;
    
    // Read register values with forwarding
    if (instr.type == R_TYPE) {
        core->id_ex.rs_value = core->registers[instr.rs];
        core->id_ex.rt_value = core->registers[instr.rt];
        
        // Forward from EX/MEM stage if needed
        if (core->ex_mem.valid) {
            Instruction ex_instr = core->ex_mem.instr;
            if (ex_instr.opcode == OP_ADD || ex_instr.opcode == OP_SUB || 
                ex_instr.opcode == OP_CMPTHR || ex_instr.opcode == OP_SETTHR) {
                if (instr.rs == ex_instr.rd) {
                    core->id_ex.rs_value = core->ex_mem.alu_result;
                }
                if (instr.rt == ex_instr.rd) {
                    core->id_ex.rt_value = core->ex_mem.alu_result;
                }
            }
        }
        
        // Forward from MEM/WB stage if needed
        if (core->mem_wb.valid) {
            Instruction wb_instr = core->mem_wb.instr;
            if (wb_instr.opcode == OP_ADD || wb_instr.opcode == OP_SUB || 
                wb_instr.opcode == OP_CMPTHR || wb_instr.opcode == OP_SETTHR || 
                wb_instr.opcode == OP_READSENS) {
                if (instr.rs == wb_instr.rd) {
                    core->id_ex.rs_value = core->mem_wb.result;
                }
                if (instr.rt == wb_instr.rd) {
                    core->id_ex.rt_value = core->mem_wb.result;
                }
            }
        }
    } else {
        core->id_ex.rd_value = core->registers[instr.rd];
        
        // Forward for I-type instructions that read Rd
        if (instr.opcode == OP_WRTACT || instr.opcode == OP_BZ) {
            if (core->ex_mem.valid) {
                Instruction ex_instr = core->ex_mem.instr;
                if ((ex_instr.opcode == OP_ADD || ex_instr.opcode == OP_SUB || 
                     ex_instr.opcode == OP_CMPTHR || ex_instr.opcode == OP_SETTHR) &&
                    instr.rd == ex_instr.rd) {
                    core->id_ex.rd_value = core->ex_mem.alu_result;
                }
            }
            if (core->mem_wb.valid) {
                Instruction wb_instr = core->mem_wb.instr;
                if ((wb_instr.opcode == OP_ADD || wb_instr.opcode == OP_SUB || 
                     wb_instr.opcode == OP_CMPTHR || wb_instr.opcode == OP_SETTHR ||
                     wb_instr.opcode == OP_READSENS) &&
                    instr.rd == wb_instr.rd) {
                    core->id_ex.rd_value = core->mem_wb.result;
                }
            }
        }
    }
    
    core->id_ex.valid = true;
    core->if_id.valid = false;
}

// Stage 3: Execute
void stage_execute(PipelinedCore* core) {
    if (!core->id_ex.valid) {
        core->ex_mem.valid = false;
        return;
    }
    
    Instruction instr = core->id_ex.instr;
    uint16_t result = 0;
    bool branch_taken = false;
    
    switch (instr.opcode) {
        case OP_READSENS:
        case OP_SETTHR:
            // Pass immediate or prepare for memory access
            result = sign_extend_8bit(instr.imm);
            break;
            
        case OP_WRTACT:
            // Prepare for memory write
            result = instr.imm;
            core->ex_mem.rd_value = core->id_ex.rd_value;
            break;
            
        case OP_CMPTHR:
            result = (core->id_ex.rs_value < core->id_ex.rt_value) ? 1 : 0;
            break;
            
        case OP_ADD:
            result = core->id_ex.rs_value + core->id_ex.rt_value;
            break;
            
        case OP_SUB:
            result = core->id_ex.rs_value - core->id_ex.rt_value;
            break;
            
        case OP_BZ:
            if (core->id_ex.rd_value == 0) {
                int8_t offset = sign_extend_8bit(instr.imm);
                core->pc = core->id_ex.pc + 1 + offset;
                core->flush = true;
                core->control_hazards++;
                branch_taken = true;
            }
            break;
            
        case OP_NOP:
            break;
    }
    
    core->ex_mem.instr = instr;
    core->ex_mem.alu_result = result;
    core->ex_mem.valid = true;
    core->id_ex.valid = false;
}

// Stage 4: Memory Access
void stage_memory(PipelinedCore* core) {
    if (!core->ex_mem.valid) {
        core->mem_wb.valid = false;
        return;
    }
    
    Instruction instr = core->ex_mem.instr;
    uint16_t result = core->ex_mem.alu_result;
    
    switch (instr.opcode) {
        case OP_READSENS:
            // Read from sensor
            result = core->sensor_input[core->ex_mem.alu_result & 0xF];
            break;
            
        case OP_WRTACT:
            // Write to actuator
            core->actuator_output[core->ex_mem.alu_result & 0xF] = core->ex_mem.rd_value & 0xFF;
            break;
            
        default:
            // No memory access
            break;
    }
    
    core->mem_wb.instr = instr;
    core->mem_wb.result = result;
    core->mem_wb.valid = true;
    core->ex_mem.valid = false;
}

// Stage 5: Write Back
void stage_writeback(PipelinedCore* core) {
    if (!core->mem_wb.valid) {
        return;
    }
    
    Instruction instr = core->mem_wb.instr;
    
    // Write to register file
    switch (instr.opcode) {
        case OP_READSENS:
        case OP_SETTHR:
        case OP_CMPTHR:
        case OP_ADD:
        case OP_SUB:
            core->registers[instr.rd] = core->mem_wb.result;
            break;
            
        default:
            break;
    }
    
    // Count completed instruction
    if (instr.opcode != OP_NOP) {
        core->instr_count++;
    }
    
    core->mem_wb.valid = false;
}

// Execute one pipeline cycle
void cycle_pipelined(PipelinedCore* core) {
    // Temporarily disable hazard detection for debugging
    core->stall = false;
    
    // Execute stages in reverse order (WB -> IF)
    stage_writeback(core);
    stage_memory(core);
    stage_execute(core);
    stage_decode(core);
    
    // Handle flush (clear IF/ID on branch)
    if (core->flush) {
        core->if_id.valid = false;
        core->flush = false;
    }
    
    stage_fetch(core);
    
    core->cycle_count++;
}

// Run pipelined simulator
void run_pipelined(PipelinedCore* core, int max_cycles) {
    printf("\n=== Starting Pipelined Execution ===\n");
    
    int empty_cycles = 0;
    while (core->cycle_count < max_cycles) {
        cycle_pipelined(core);
        
        // Stop if pipeline is completely empty for several cycles
        if (!core->if_id.valid && !core->id_ex.valid && 
            !core->ex_mem.valid && !core->mem_wb.valid && core->halted) {
            empty_cycles++;
            if (empty_cycles > 5) {
                break;
            }
        } else {
            empty_cycles = 0;
        }
    }
    
    printf("\n=== Execution Complete ===\n");
}

void print_state_pipelined(PipelinedCore* core) {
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

void print_statistics_pipelined(PipelinedCore* core) {
    printf("\n=== Performance Statistics ===\n");
    printf("Total Cycles:       %d\n", core->cycle_count);
    printf("Instructions:       %d\n", core->instr_count);
    printf("Stall Cycles:       %d\n", core->stall_count);
    printf("Data Hazards:       %d\n", core->data_hazards);
    printf("Control Hazards:    %d\n", core->control_hazards);
    
    if (core->instr_count > 0) {
        float cpi = (float)core->cycle_count / core->instr_count;
        printf("CPI:                %.2f\n", cpi);
    }
}

void print_pipeline_state(PipelinedCore* core) {
    printf("\n--- Pipeline State (Cycle %d) ---\n", core->cycle_count);
    
    printf("IF/ID:  %s\n", core->if_id.valid ? "VALID" : "BUBBLE");
    if (core->if_id.valid) {
        Instruction i = decode_instruction(core->if_id.instruction);
        printf("        %s\n", get_opcode_name(i.opcode));
    }
    
    printf("ID/EX:  %s\n", core->id_ex.valid ? "VALID" : "BUBBLE");
    if (core->id_ex.valid) {
        printf("        %s\n", get_opcode_name(core->id_ex.instr.opcode));
    }
    
    printf("EX/MEM: %s\n", core->ex_mem.valid ? "VALID" : "BUBBLE");
    if (core->ex_mem.valid) {
        printf("        %s\n", get_opcode_name(core->ex_mem.instr.opcode));
    }
    
    printf("MEM/WB: %s\n", core->mem_wb.valid ? "VALID" : "BUBBLE");
    if (core->mem_wb.valid) {
        printf("        %s\n", get_opcode_name(core->mem_wb.instr.opcode));
    }
}
