/*
 * ISA Definition for IoT Sensor Control Core
 * Team: SmartCore Designers
 * 16-bit Instruction Set Architecture
 */

#ifndef ISA_H
#define ISA_H

#include <stdint.h>

// Opcode definitions
#define OP_READSENS  0x0
#define OP_WRTACT    0x1
#define OP_SETTHR    0x2
#define OP_CMPTHR    0x3
#define OP_ADD       0x4
#define OP_SUB       0x5
#define OP_BZ        0x6
#define OP_NOP       0xF

// Instruction format types
typedef enum {
    R_TYPE,  // Register format: opcode, rs, rt, rd
    I_TYPE   // Immediate format: opcode, rd, immediate
} InstrType;

// Decoded instruction structure
typedef struct {
    uint8_t opcode;     // 4 bits
    uint8_t rs;         // 4 bits (R-type)
    uint8_t rt;         // 4 bits (R-type)
    uint8_t rd;         // 4 bits
    uint8_t imm;        // 8 bits (I-type)
    InstrType type;
} Instruction;

// Function prototypes
Instruction decode_instruction(uint16_t raw_instr);
uint16_t encode_instruction(Instruction instr);
const char* get_opcode_name(uint8_t opcode);
int8_t sign_extend_8bit(uint8_t value);

#endif // ISA_H
