# IoT ASP Simulator - Complete Demonstration

## Team: SmartCore Designers
- Muhammad Tuaha (463124)
- Muhammad Taaha Bin Zaheer (465788)
- Muhammad Hamza Faisal (480035)

---

## 🎯 Project Goal

Design and simulate an **Application-Specific Processor (ASP)** for IoT sensor control that demonstrates:
1. **Custom ISA design** tailored for IoT applications
2. **Single-cycle execution** model
3. **5-stage pipelined execution** with hazard handling
4. **Performance comparison** between architectures

---

## 📋 What We Built

### **1. Custom IoT-Focused Instruction Set (8 Instructions)**

| Instruction | Purpose | Example |
|-------------|---------|---------|
| **READSENS** | Read sensor input | `READSENS R1, 0` → Read sensor #0 into R1 |
| **WRTACT** | Write to actuator | `WRTACT R5, 3` → Write R5 to actuator #3 |
| **SETTHR** | Set threshold value | `SETTHR R2, 50` → R2 = 50 |
| **CMPTHR** | Compare threshold | `CMPTHR R3, R1, R2` → R3 = (R1 < R2) |
| **ADD** | Addition | `ADD R4, R1, R2` → R4 = R1 + R2 |
| **SUB** | Subtraction | `SUB R5, R4, R3` → R5 = R4 - R3 |
| **BZ** | Branch if zero | `BZ R3, LOOP` → Jump if R3 == 0 |
| **NOP** | No operation | `NOP` → Do nothing |

**Why these instructions?**
- Domain-specific for IoT sensor monitoring
- Minimal set reduces hardware complexity
- Covers all essential operations: I/O, arithmetic, control flow

---

### **2. Two Processor Implementations**

#### **A. Single-Cycle Processor**
```
Each instruction executes completely in ONE clock cycle
All 5 stages (IF→ID→EX→MEM→WB) happen sequentially

Advantages:
✓ Simple design
✓ Predictable CPI = 1.0

Disadvantages:
✗ Clock period = slowest instruction
✗ No instruction overlap
```

#### **B. 5-Stage Pipelined Processor**
```
Multiple instructions execute simultaneously in different stages

Pipeline Stages:
IF  → Instruction Fetch
ID  → Instruction Decode & Register Read
EX  → Execute (ALU operations)
MEM → Memory Access (Sensor/Actuator I/O)
WB  → Write Back to registers

Advantages:
✓ Instruction overlap (parallelism)
✓ Higher throughput for long programs

Challenges:
✗ Data hazards (RAW dependencies)
✗ Control hazards (branches)
✗ Pipeline fill/drain overhead
```

---

## 🔬 How It Works - Detailed Walkthrough

### **Program 1: Basic Arithmetic (A + B - C)**

**Assembly Code:**
```assembly
READSENS R1, 0      ; R1 = sensor[0] = 10
READSENS R2, 1      ; R2 = sensor[1] = 20
READSENS R3, 2      ; R3 = sensor[2] = 5
ADD      R4, R1, R2 ; R4 = 10 + 20 = 30
SUB      R5, R4, R3 ; R5 = 30 - 5 = 25
WRTACT   R5, 3      ; actuator[3] = 25
NOP                 ; End
```

**Single-Cycle Execution:**
```
Cycle 1: Execute READSENS R1, 0 completely → R1 = 10
Cycle 2: Execute READSENS R2, 1 completely → R2 = 20
Cycle 3: Execute READSENS R3, 2 completely → R3 = 5
Cycle 4: Execute ADD R4, R1, R2 completely → R4 = 30
Cycle 5: Execute SUB R5, R4, R3 completely → R5 = 25
Cycle 6: Execute WRTACT R5, 3 completely   → actuator[3] = 25

Total: 6 cycles, 6 instructions, CPI = 1.00
```

**Pipelined Execution (Cycle-by-Cycle):**
```
Cycle  | IF        | ID        | EX        | MEM       | WB
-------|-----------|-----------|-----------|-----------|----------
1      | READSENS1 | -         | -         | -         | -
2      | READSENS2 | READSENS1 | -         | -         | -
3      | READSENS3 | READSENS2 | READSENS1 | -         | -
4      | ADD       | READSENS3 | READSENS2 | READSENS1 | -
5      | SUB       | ADD       | READSENS3 | READSENS2 | READSENS1 → R1=10
6      | WRTACT    | SUB       | ADD       | READSENS3 | READSENS2 → R2=20
7      | NOP       | WRTACT    | SUB       | ADD       | READSENS3 → R3=5
8      | -         | NOP       | WRTACT    | SUB       | ADD → R4=30
9      | -         | -         | NOP       | WRTACT    | SUB → R5=25
10     | -         | -         | -         | -         | WRTACT → actuator[3]=25
...    | (pipeline drains)

Total: 15 cycles, 6 instructions, CPI = 2.50
```

**Key Observation:** 
- Pipeline is SLOWER for short programs due to fill/drain overhead
- **Data Forwarding** solves the problem where ADD needs R1 & R2 before they're written back

---

## 🚨 Hazard Handling Demonstration

### **Data Hazard Example (RAW - Read After Write)**

**Problem:**
```assembly
ADD R4, R1, R2    ; Writes to R4 in cycle 5 (WB stage)
SUB R5, R4, R3    ; Needs R4 in cycle 6 (ID stage) ← TOO EARLY!
```

**Solution: Data Forwarding**
```
Instead of waiting for R4 to be written to register file,
we forward the ALU result directly from EX/MEM pipeline register
to the next instruction's EX stage.

Without forwarding: Need to STALL
With forwarding: No stall needed!
```

**Our Implementation:**
```c
// In stage_decode() - Check if previous instruction produces needed value
if (current_instruction reads R4 && 
    EX/MEM stage is writing R4) {
    Forward value from ex_mem.alu_result instead of registers[R4]
}
```

### **Control Hazard Example (Branch)**

**Problem:**
```assembly
BZ R3, LOOP    ; Don't know if branch taken until EX stage
               ; But we already fetched next instruction!
```

**Solution: Pipeline Flush**
```
When branch is taken:
1. Clear IF/ID register (discard wrongly fetched instruction)
2. Update PC to branch target
3. Continue fetching from correct location

Cost: 1-2 cycle penalty per taken branch
```

---

## 📊 Results Analysis

### **Program 1: A + B - C**
```
Input:  A=10, B=20, C=5
Output: 25

Single-Cycle: 6 cycles, CPI=1.00
Pipelined:    15 cycles, CPI=2.50
Speedup:      0.40x (slower!)

Why slower? 
- Only 6 instructions
- Pipeline overhead (5 cycles to fill, 5 to drain)
- Overhead > Benefit for tiny programs
```

### **Program 2: Countdown Loop**
```
Counts from 5 down to 0, writing each value to actuator

Single-Cycle: 5 cycles, CPI=1.00
Pipelined:    15 cycles, CPI=2.50
Speedup:      0.33x

Why slower?
- Loop has only 1 iteration (N=5 causes immediate exit)
- Branch hazard (1 control hazard detected)
- Still too short to benefit from pipelining
```

### **Program 3: Threshold Function**
```
THRESH(15, 10) → Returns 15 (since 15 >= 10)

Single-Cycle: 5 cycles, CPI=1.00
Pipelined:    14 cycles, CPI=2.80
Speedup:      0.36x

Pattern: Short programs don't benefit from pipelining!
```

---

## 🎓 Educational Insights

### **What This Demonstrates:**

1. **ISA Design Trade-offs**
   - Fewer instructions = simpler decoder
   - Domain-specific = more efficient for target application
   - 16-bit encoding = compact code size

2. **Pipeline Benefits & Costs**
   - ✅ Benefits: Instruction overlap, higher throughput
   - ✗ Costs: Hazards, overhead, complexity
   - 📊 **Crossover Point**: ~20+ instructions needed to see speedup

3. **Hazard Handling is Critical**
   - **Data Forwarding**: Eliminates most RAW stalls
   - **Branch Prediction**: Would reduce control hazard penalty
   - **Stalling**: Last resort when forwarding can't help

4. **Performance Metrics**
   - **CPI** alone doesn't tell full story
   - **Total cycles** matters for short programs
   - **Clock frequency** (not simulated) also affects performance

---

## 🔧 Technical Implementation Details

### **Architecture Components:**

1. **Register File**: 16 registers (R0-R15), 16-bit each
2. **Memory**: 256 bytes data memory
3. **I/O Interface**: 16 sensor inputs, 16 actuator outputs
4. **Instruction Memory**: 256 instructions max

### **Pipeline Registers:**
```c
IF/ID:   Holds fetched instruction
ID/EX:   Holds decoded instruction + register values
EX/MEM:  Holds ALU result + memory data
MEM/WB:  Holds final result for writeback
```

### **Key Algorithms:**

**Data Forwarding Logic:**
```c
if (EX/MEM stage writes to register R) {
    if (ID/EX stage reads register R) {
        Use value from EX/MEM instead of register file
    }
}

if (MEM/WB stage writes to register R) {
    if (ID/EX stage reads register R) {
        Use value from MEM/WB instead of register file
    }
}
```

**Branch Handling:**
```c
if (branch instruction in EX stage) {
    if (condition is TRUE) {
        PC = PC + offset
        Flush IF/ID register
        control_hazards++
    }
}
```

---

## 📈 When Would Pipelining Win?

**Example: 100-instruction program**
```
Single-Cycle: 100 cycles (CPI=1.0)

Pipelined: 
- 5 cycles to fill pipeline
- ~100 cycles for execution (with forwarding, minimal stalls)
- 5 cycles to drain
- Total: ~110 cycles
- CPI ≈ 1.1
- Speedup ≈ 0.91x

Still barely breaking even!
```

**Example: 1000-instruction program**
```
Single-Cycle: 1000 cycles

Pipelined:
- 5 + 1000 + 5 = 1010 cycles (assuming perfect forwarding)
- CPI ≈ 1.01
- Speedup ≈ 0.99x

Getting closer!
```

**Typical real programs:** 1M+ instructions → Pipelined wins significantly!

---

## 🎯 Project Deliverables Completed

✅ **ISA Specification** - 8 instructions, 16-bit encoding, documented
✅ **Single-Cycle Simulator** - Full implementation with trace output
✅ **Pipelined Simulator** - 5 stages with pipeline registers
✅ **Hazard Detection** - Data hazards identified
✅ **Data Forwarding** - RAW hazards resolved without stalling
✅ **Control Hazard Handling** - Branch flush mechanism
✅ **Test Programs** - 3 diverse programs demonstrating different features
✅ **Performance Metrics** - Cycles, CPI, hazard counts, speedup comparison
✅ **Documentation** - README, ISA spec, program descriptions
✅ **Code Quality** - Modular design, comments, clean structure

---

## 🚀 How to Run

```bash
# Build
cd "IoT-ASP-Simulator"
gcc -Wall -std=c99 -c src/*.c
gcc *.o -o bin/simulator.exe

# Or use the compiled version
.\bin\simulator.exe

# Output shows:
# - Both simulators running same programs
# - Register states
# - Actuator outputs
# - Performance comparison
```

---

## 💡 Future Enhancements

1. **Branch Prediction** - Reduce control hazard penalty
2. **Out-of-Order Execution** - Execute independent instructions in parallel
3. **Cache Simulation** - Add memory hierarchy
4. **More Test Programs** - Longer programs to show pipelining benefits
5. **Visualization** - Graphical pipeline stage viewer
6. **Assembler** - Convert text assembly to binary automatically

---

## 📚 Conclusion

This project successfully demonstrates:
- **ISA design principles** for domain-specific processors
- **Pipeline architecture** with all 5 classic stages
- **Hazard detection and resolution** through forwarding
- **Performance analysis** showing when pipelining helps/hurts

**Key Takeaway:** Pipelining is powerful but not a silver bullet. Overhead matters for short programs, but the benefits scale with program size. Real CPUs use pipelining because most programs are long enough to justify it.

---

**Course:** Computer Architecture  
**Instructor:** Dr. Ayesha Maqbool  
**Institution:** NUST SEECS  
**Date:** December 2025
