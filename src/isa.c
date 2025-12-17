/*
 * ISA Implementation - Instruction encoding/decoding
 */

#include "isa.h"
#include <stdio.h>

// Decode 16-bit instruction into components
Instruction decode_instruction(uint16_t raw_instr) {
    Instruction instr;
    
    // Extract opcode (bits 15-12)
    instr.opcode = (raw_instr >> 12) & 0xF;
    
    // Determine instruction type based on opcode
    if (instr.opcode == OP_CMPTHR || instr.opcode == OP_ADD || instr.opcode == OP_SUB) {
        // R-Type instruction
        instr.type = R_TYPE;
        instr.rs = (raw_instr >> 8) & 0xF;  // bits 11-8
        instr.rt = (raw_instr >> 4) & 0xF;  // bits 7-4
        instr.rd = raw_instr & 0xF;         // bits 3-0
        instr.imm = 0;
    } else {
        // I-Type instruction
        instr.type = I_TYPE;
        instr.rd = (raw_instr >> 8) & 0xF;  // bits 11-8
        instr.imm = raw_instr & 0xFF;       // bits 7-0
        instr.rs = 0;
        instr.rt = 0;
    }
    
    return instr;
}

// Encode instruction components into 16-bit value
uint16_t encode_instruction(Instruction instr) {
    uint16_t encoded = 0;
    
    // Set opcode (bits 15-12)
    encoded |= ((uint16_t)instr.opcode & 0xF) << 12;
    
    if (instr.type == R_TYPE) {
        // R-Type: opcode | rs | rt | rd
        encoded |= ((uint16_t)instr.rs & 0xF) << 8;
        encoded |= ((uint16_t)instr.rt & 0xF) << 4;
        encoded |= ((uint16_t)instr.rd & 0xF);
    } else {
        // I-Type: opcode | rd | immediate
        encoded |= ((uint16_t)instr.rd & 0xF) << 8;
        encoded |= ((uint16_t)instr.imm & 0xFF);
    }
    
    return encoded;
}

// Get human-readable opcode name
const char* get_opcode_name(uint8_t opcode) {
    switch(opcode) {
        case OP_READSENS: return "READSENS";
        case OP_WRTACT:   return "WRTACT";
        case OP_SETTHR:   return "SETTHR";
        case OP_CMPTHR:   return "CMPTHR";
        case OP_ADD:      return "ADD";
        case OP_SUB:      return "SUB";
        case OP_BZ:       return "BZ";
        case OP_NOP:      return "NOP";
        default:          return "UNKNOWN";
    }
}

// Sign-extend 8-bit immediate to signed 8-bit
int8_t sign_extend_8bit(uint8_t value) {
    if (value & 0x80) {  // Check if MSB is set
        return (int8_t)(value | 0xFFFFFF00);  // Sign extend
    }
    return (int8_t)value;
}
