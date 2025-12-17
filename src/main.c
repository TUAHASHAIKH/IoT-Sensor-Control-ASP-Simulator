/*
 * Main Driver Program
 * Runs both single-cycle and pipelined simulators
 */

#include <stdio.h>
#include <stdlib.h>
#include "isa.h"
#include "single_cycle.h"
#include "pipelined.h"

// Program 1: A + B - C
uint16_t program1[] = {
    0x0100,  // READSENS R1, 0
    0x0201,  // READSENS R2, 1
    0x0302,  // READSENS R3, 2
    0x4124,  // ADD R4, R1, R2
    0x5435,  // SUB R5, R4, R3
    0x1503,  // WRTACT R5, 3
    0xF000   // NOP
};

// Program 2: Countdown loop
uint16_t program2[] = {
    0x0100,  // READSENS R1, 0
    0x0200,  // SETTHR R2, 0
    0x0401,  // SETTHR R4, 1
    0x3123,  // LOOP: CMPTHR R3, R1, R2
    0x6304,  // BZ R3, END (offset +4 to skip to NOP)
    0x1101,  // WRTACT R1, 1
    0x5114,  // SUB R1, R1, R4
    0x63FC,  // BZ R3, LOOP (offset -4 back to CMPTHR)
    0xF000   // END: NOP
};

// Program 3: Threshold function
uint16_t program3[] = {
    0x3213,  // CMPTHR R3, R2, R1
    0x6302,  // BZ R3, RETURN0 (offset +2)
    0x4100,  // ADD R0, R1, R0
    0x6301,  // BZ R3, END_FUNC (offset +1)
    0x0200,  // RETURN0: SETTHR R0, 0
    0xF000   // END_FUNC: NOP
};

void setup_test_data_prog1(SingleCycleCore* sc, PipelinedCore* pc) {
    // Set sensor inputs: A=10, B=20, C=5
    if (sc) {
        sc->sensor_input[0] = 10;
        sc->sensor_input[1] = 20;
        sc->sensor_input[2] = 5;
    }
    if (pc) {
        pc->sensor_input[0] = 10;
        pc->sensor_input[1] = 20;
        pc->sensor_input[2] = 5;
    }
}

void setup_test_data_prog2(SingleCycleCore* sc, PipelinedCore* pc) {
    // Set N = 5
    if (sc) sc->sensor_input[0] = 5;
    if (pc) pc->sensor_input[0] = 5;
}

void setup_test_data_prog3(SingleCycleCore* sc, PipelinedCore* pc) {
    // Test THRESH(15, 10) - should return 15
    if (sc) {
        sc->registers[1] = 15;  // x = 15
        sc->registers[2] = 10;  // T = 10
    }
    if (pc) {
        pc->registers[1] = 15;
        pc->registers[2] = 10;
    }
}

void run_test(const char* name, uint16_t* program, int prog_size, 
              void (*setup_func)(SingleCycleCore*, PipelinedCore*)) {
    printf("\n");
    printf("========================================\n");
    printf("  TEST: %s\n", name);
    printf("========================================\n");
    
    // Single-cycle simulation
    SingleCycleCore sc;
    init_single_cycle(&sc);
    load_program(&sc, program, prog_size);
    if (setup_func) setup_func(&sc, NULL);
    
    printf("\n--- SINGLE-CYCLE SIMULATOR ---\n");
    run_single_cycle(&sc, 1000);
    print_state(&sc);
    print_statistics(&sc);
    
    // Pipelined simulation
    PipelinedCore pc;
    init_pipelined(&pc);
    load_program_pipelined(&pc, program, prog_size);
    if (setup_func) setup_func(&sc, &pc);  // Pass sc again to set up pc sensors
    
    printf("\n--- PIPELINED SIMULATOR ---\n");
    run_pipelined(&pc, 1000);
    print_state_pipelined(&pc);
    print_statistics_pipelined(&pc);
    
    // Performance comparison
    printf("\n--- PERFORMANCE COMPARISON ---\n");
    printf("Single-Cycle Cycles: %d\n", sc.cycle_count);
    printf("Pipelined Cycles:    %d\n", pc.cycle_count);
    
    if (pc.cycle_count > 0) {
        float speedup = (float)sc.cycle_count / pc.cycle_count;
        printf("Speedup:             %.2fx\n", speedup);
    }
    
    printf("\n");
}

int main(int argc, char* argv[]) {
    printf("IoT Sensor Control ASP Simulator\n");
    printf("Team: SmartCore Designers\n");
    printf("================================\n");
    
    // Run all test programs
    run_test("Program 1: A + B - C", program1, 7, setup_test_data_prog1);
    run_test("Program 2: Countdown Loop", program2, 9, setup_test_data_prog2);
    run_test("Program 3: Threshold Function", program3, 6, setup_test_data_prog3);
    
    printf("\n========================================\n");
    printf("  All Tests Complete\n");
    printf("========================================\n");
    
    return 0;
}
