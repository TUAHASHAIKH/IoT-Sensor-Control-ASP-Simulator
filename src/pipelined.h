/*
 * 5-Stage Pipelined Processor Simulator
 * Stages: IF -> ID -> EX -> MEM -> WB
 */

#ifndef PIPELINED_H
#define PIPELINED_H

#include "isa.h"
#include <stdint.h>
#include <stdbool.h>

#define NUM_REGISTERS 16
#define MEMORY_SIZE 256
#define MAX_INSTRUCTIONS 256

// Pipeline register structures
typedef struct {
    uint16_t instruction;
    uint16_t pc;
    bool valid;
} IF_ID_Register;

typedef struct {
    Instruction instr;
    uint16_t pc;
    uint16_t rs_value;
    uint16_t rt_value;
    uint16_t rd_value;  // For WRTACT and BZ
    bool valid;
} ID_EX_Register;

typedef struct {
    Instruction instr;
    uint16_t alu_result;
    uint16_t rt_value;  // For store operations
    uint16_t rd_value;  // For WRTACT
    bool valid;
} EX_MEM_Register;

typedef struct {
    Instruction instr;
    uint16_t result;
    bool valid;
} MEM_WB_Register;

// Pipelined processor state
typedef struct {
    // Architectural state
    uint16_t registers[NUM_REGISTERS];
    uint8_t memory[MEMORY_SIZE];
    uint8_t sensor_input[16];
    uint8_t actuator_output[16];
    uint16_t instruction_memory[MAX_INSTRUCTIONS];
    uint16_t pc;
    
    // Pipeline registers
    IF_ID_Register if_id;
    ID_EX_Register id_ex;
    EX_MEM_Register ex_mem;
    MEM_WB_Register mem_wb;
    
    // Control signals
    bool stall;
    bool flush;
    int stall_cycles;
    
    // Statistics
    uint32_t cycle_count;
    uint32_t instr_count;
    uint32_t stall_count;
    uint32_t data_hazards;
    uint32_t control_hazards;
    bool halted;
} PipelinedCore;

// Function prototypes
void init_pipelined(PipelinedCore* core);
void load_program_pipelined(PipelinedCore* core, uint16_t* program, int size);
void run_pipelined(PipelinedCore* core, int max_cycles);
void cycle_pipelined(PipelinedCore* core);
void stage_fetch(PipelinedCore* core);
void stage_decode(PipelinedCore* core);
void stage_execute(PipelinedCore* core);
void stage_memory(PipelinedCore* core);
void stage_writeback(PipelinedCore* core);
bool detect_hazards(PipelinedCore* core);
void print_state_pipelined(PipelinedCore* core);
void print_statistics_pipelined(PipelinedCore* core);
void print_pipeline_state(PipelinedCore* core);

#endif // PIPELINED_H
