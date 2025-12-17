# ISA Specification Document

## IoT Sensor Control Core - Instruction Set Architecture

### Overview
- **Architecture Type**: Load-Store, RISC-style
- **Word Size**: 16-bit instructions, 16-bit data
- **Registers**: 16 general-purpose registers (R0-R15)
- **Address Space**: 256 bytes data memory
- **I/O**: 16 sensor inputs, 16 actuator outputs

---

## Instruction Formats

### R-Type (Register Operations)
```
 15  14  13  12 | 11  10   9   8 |  7   6   5   4 |  3   2   1   0
+---------------+----------------+----------------+----------------+
|    Opcode     |      Rs        |      Rt        |      Rd        |
+---------------+----------------+----------------+----------------+
```

**Used by**: CMPTHR, ADD, SUB

### I-Type (Immediate Operations)
```
 15  14  13  12 | 11  10   9   8 |  7   6   5   4   3   2   1   0
+---------------+----------------+---------------------------------+
|    Opcode     |      Rd        |          Immediate              |
+---------------+----------------+---------------------------------+
```

**Used by**: READSENS, WRTACT, SETTHR, BZ

---

## Instruction Set

| Mnemonic | Opcode | Format | Description |
|----------|--------|--------|-------------|
| READSENS | 0000   | I-type | Read from sensor input |
| WRTACT   | 0001   | I-type | Write to actuator output |
| SETTHR   | 0010   | I-type | Load immediate value |
| CMPTHR   | 0011   | R-type | Compare (less-than) |
| ADD      | 0100   | R-type | Add registers |
| SUB      | 0101   | R-type | Subtract registers |
| BZ       | 0110   | I-type | Branch if zero |
| NOP      | 1111   | -      | No operation |

---

## Detailed Instruction Descriptions

### READSENS Rd, Imm
**Opcode**: 0000  
**Format**: I-type  
**Operation**: `R[Rd] ← Sensor_Input[Imm]`

Reads a value from the sensor interface at address `Imm` and stores it in register `Rd`.

**Example**: `READSENS R1, 5` → Read sensor #5 into R1

---

### WRTACT Rd, Imm
**Opcode**: 0001  
**Format**: I-type  
**Operation**: `Actuator_Output[Imm] ← R[Rd]`

Writes the value in register `Rd` to the actuator interface at address `Imm`.

**Example**: `WRTACT R2, 3` → Write R2 to actuator #3

---

### SETTHR Rd, Imm
**Opcode**: 0010  
**Format**: I-type  
**Operation**: `R[Rd] ← SignExtend(Imm)`

Loads an 8-bit immediate value (sign-extended) into register `Rd`.

**Example**: `SETTHR R3, 50` → R3 = 50

---

### CMPTHR Rd, Rs, Rt
**Opcode**: 0011  
**Format**: R-type  
**Operation**: `R[Rd] ← (R[Rs] < R[Rt]) ? 1 : 0`

Compares two registers. Sets `Rd` to 1 if `Rs < Rt`, otherwise sets to 0.

**Example**: `CMPTHR R4, R1, R2` → R4 = (R1 < R2)

---

### ADD Rd, Rs, Rt
**Opcode**: 0100  
**Format**: R-type  
**Operation**: `R[Rd] ← R[Rs] + R[Rt]`

Adds two registers and stores result in `Rd`.

**Example**: `ADD R5, R1, R2` → R5 = R1 + R2

---

### SUB Rd, Rs, Rt
**Opcode**: 0101  
**Format**: R-type  
**Operation**: `R[Rd] ← R[Rs] - R[Rt]`

Subtracts `Rt` from `Rs` and stores result in `Rd`.

**Example**: `SUB R6, R7, R3` → R6 = R7 - R3

---

### BZ Rd, Imm
**Opcode**: 0110  
**Format**: I-type  
**Operation**: `if (R[Rd] == 0) PC ← PC + 1 + SignExtend(Imm)`

Branches to `PC + 1 + offset` if register `Rd` is zero. Offset is sign-extended.

**Example**: `BZ R4, -3` → If R4 == 0, jump back 3 instructions

---

### NOP
**Opcode**: 1111  
**Format**: Special  
**Operation**: No operation

Does nothing. Used for pipeline bubbles and program termination.

---

## Pipeline Stages

Each instruction flows through 5 stages:

1. **IF (Instruction Fetch)**: Fetch instruction from memory
2. **ID (Instruction Decode)**: Decode and read registers
3. **EX (Execute)**: Perform ALU operation or address calculation
4. **MEM (Memory Access)**: Access data memory or I/O
5. **WB (Write Back)**: Write result to register file

### Stage Usage by Instruction

| Instruction | IF | ID | EX | MEM | WB |
|-------------|----|----|----|----|-----|
| READSENS    | ✓  | ✓  | ✓  | ✓   | ✓   |
| WRTACT      | ✓  | ✓  | ✓  | ✓   | -   |
| SETTHR      | ✓  | ✓  | ✓  | -   | ✓   |
| CMPTHR      | ✓  | ✓  | ✓  | -   | ✓   |
| ADD         | ✓  | ✓  | ✓  | -   | ✓   |
| SUB         | ✓  | ✓  | ✓  | -   | ✓   |
| BZ          | ✓  | ✓  | ✓  | -   | -   |
| NOP         | ✓  | -  | -  | -   | -   |

---

## Encoding Examples

### R-Type Encoding: ADD R5, R1, R2
```
Opcode=0100, Rs=0001, Rt=0010, Rd=0101
Binary: 0100 0001 0010 0101
Hex:    0x4125
```

### I-Type Encoding: READSENS R1, 5
```
Opcode=0000, Rd=0001, Imm=00000101
Binary: 0000 0001 0000 0101
Hex:    0x0105
```

### I-Type Encoding: BZ R3, -6
```
Opcode=0110, Rd=0011, Imm=11111010 (two's complement of 6)
Binary: 0110 0011 1111 1010
Hex:    0x63FA
```

---

## Design Rationale

### Why 16-bit?
- Suitable for embedded IoT applications
- Compact code size
- Simple decoder logic
- Adequate for sensor/actuator control

### Why This Instruction Set?
- **Domain-specific**: Tailored for IoT sensor monitoring
- **Minimal**: Only 8 instructions reduce hardware complexity
- **Complete**: Sufficient for threshold comparison, data processing, and control flow
- **Pipeline-friendly**: Most operations complete in 1 cycle per stage

### Register R0 Convention
R0 is a general-purpose register but commonly used for function return values in our calling convention.

---

## Calling Convention (for Functions)

- **Arguments**: R1, R2, R3, R4
- **Return value**: R0
- **Temporary**: R5-R15
- **Caller-saved**: All registers (simplified)

---

## Addressing Modes

1. **Register Direct**: Operands in registers (R-type)
2. **Immediate**: 8-bit constant in instruction (I-type)
3. **PC-relative**: Branch offset relative to PC (BZ)
4. **Direct I/O**: Immediate specifies sensor/actuator ID
