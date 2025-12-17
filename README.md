# IoT Sensor Control ASP Simulator

**Team: SmartCore Designers**
- Muhammad Tuaha (463124) - ISA Design Lead
- Muhammad Taaha Bin Zaheer (465788) - Coding & Simulation Lead
- Muhammad Hamza Faisal (480035) - Documentation & Testing Lead

## Project Overview

This project implements a complete Application-Specific Processor (ASP) simulator for IoT sensor control applications. The simulator includes both single-cycle and 5-stage pipelined processor models with hazard detection and handling.

## Features

### Custom ISA (8 Instructions)
- **READSENS** - Read sensor input
- **WRTACT** - Write to actuator output
- **SETTHR** - Set threshold/immediate value
- **CMPTHR** - Compare threshold (less-than)
- **ADD** - Addition
- **SUB** - Subtraction
- **BZ** - Branch if zero
- **NOP** - No operation

### Two Processor Models
1. **Single-Cycle Processor**
   - One instruction per cycle
   - Simple execution model
   - CPI = 1.0

2. **5-Stage Pipelined Processor**
   - Pipeline stages: IF → ID → EX → MEM → WB
   - Data hazard detection
   - Control hazard handling (branch flush)
   - Stall logic for dependencies
   - Improved CPI and throughput

## Directory Structure

```
IoT-ASP-Simulator/
├── src/                    # Source code
│   ├── isa.h/.c           # ISA definitions and encoding/decoding
│   ├── single_cycle.h/.c  # Single-cycle simulator
│   ├── pipelined.h/.c     # Pipelined simulator with hazards
│   └── main.c             # Main driver with test programs
├── programs/              # Assembly programs (documentation)
├── tests/                 # Test cases and verification
├── docs/                  # Documentation and reports
├── output/                # Execution traces and results
├── Makefile              # Build configuration
└── README.md             # This file
```

## Building and Running

### Prerequisites
- GCC compiler (MinGW on Windows)
- Make utility

### Build
```bash
make
```

### Run Simulator
```bash
make run
```

### Clean Build
```bash
make clean
```

## Test Programs Included

### Program 1: Basic Arithmetic (A + B - C)
- Reads 3 sensor values
- Computes (A + B) - C
- Writes result to actuator
- Tests: Sequential execution, I/O operations

### Program 2: Countdown Loop
- Counts down from N to 0
- Uses branching for loop control
- Tests: Control flow, loops, branches

### Program 3: Threshold Function
- Implements THRESH(x, T) - returns x if x ≥ T, else 0
- Tests: Function calls, conditional logic

## Output

The simulator provides:
- **Register state** after execution
- **Actuator outputs** (I/O results)
- **Performance metrics**:
  - Total cycles
  - Instructions executed
  - CPI (Cycles Per Instruction)
  - Stall cycles (pipelined only)
  - Data/control hazards (pipelined only)
  - Speedup comparison

## Implementation Details

### Instruction Encoding (16-bit)

**R-Type Format:**
```
[15:12] Opcode | [11:8] Rs | [7:4] Rt | [3:0] Rd
```

**I-Type Format:**
```
[15:12] Opcode | [11:8] Rd | [7:0] Immediate
```

### Pipeline Hazards

**Data Hazards:**
- RAW (Read After Write) dependencies detected
- Stall inserted when necessary
- Future: Forwarding paths can be added

**Control Hazards:**
- Branch resolved in EX stage
- Pipeline flush on branch taken
- 1-cycle penalty per branch

## Performance Expectations

- **Single-Cycle**: 1 cycle per instruction (CPI = 1.0)
- **Pipelined**: ~0.6-0.8 CPI with hazards
- **Speedup**: ~1.2-1.5x for typical programs

## Future Enhancements

1. Data forwarding (reduce stalls)
2. Branch prediction
3. More sophisticated assembler
4. Cycle-by-cycle visualization
5. Extended ISA (more instructions)
6. Cache simulation

## Course Information

- **Course**: Computer Architecture
- **Instructor**: Dr. Ayesha Maqbool
- **Institution**: NUST SEECS
- **Semester**: Fall 2025

## License

Academic project - for educational purposes only.
# IoT-Sensor-Control-ASP-Simulator
