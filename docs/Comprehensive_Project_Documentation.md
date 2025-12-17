# IoT Sensor Control ASP Simulator — Comprehensive Documentation

Team: SmartCore Designers
- Muhammad Tuaha (463124) — ISA Design Lead
- Muhammad Taaha Bin Zaheer (465788) — Coding & Simulation Lead
- Muhammad Hamza Faisal (480035) — Documentation & Testing Lead

Date: December 2025

---

## 1. Executive Summary

This project implements a complete Application-Specific Processor (ASP) simulator tailored for IoT sensor-control workloads. It includes:
- A compact, domain-focused ISA with 8 instructions (I/O, arithmetic, branch).
- Two CPU models:
  - Single-cycle core (one instruction completes per cycle; CPI ≈ 1.0).
  - 5‑stage pipelined core (IF → ID → EX → MEM → WB) with hazard handling (forwarding and branch flush).
- Test programs that demonstrate I/O, arithmetic, control flow, and thresholds.
- Performance statistics (cycles, instructions, CPI, counts of hazards).

The simulator runs entirely in software (C99). Sensor/actuator I/O is modeled as arrays; programs are encoded as 16‑bit instructions and executed by either core. The pipeline model implements realistic forwarding across stages and control hazard flushing on taken branches.

---

## 2. Repository Overview

- Code entry points and structure:
  - [src/main.c](../src/main.c) — builds and runs 3 demo programs on both cores.
  - [src/isa.h](../src/isa.h), [src/isa.c](../src/isa.c) — ISA definitions and encode/decode utilities.
  - [src/single_cycle.h](../src/single_cycle.h), [src/single_cycle.c](../src/single_cycle.c) — single‑cycle CPU simulator.
  - [src/pipelined.h](../src/pipelined.h), [src/pipelined.c](../src/pipelined.c) — 5‑stage pipelined CPU simulator with hazards.
- Documentation and demos:
  - [README.md](../README.md) — quick overview and build instructions.
  - [docs/ISA_Specification.md](ISA_Specification.md) — ISA bit‑level spec and formats.
  - [DEMO.md](../DEMO.md) — conceptual demo and results discussion.
  - [programs/program1.md](../programs/program1.md), [programs/program2.md](../programs/program2.md), [programs/program3.md](../programs/program3.md) — program listings, encodings, behaviors.
- Build system: [Makefile](../Makefile)
- Outputs: `output/` (optional traces), `bin/` (simulator executable), `build/` (objects).

---

## 3. How to Build and Run

Prerequisites (Windows):
- GCC (e.g., MinGW) and `make` available in PATH.

Build and run via Makefile:
```bash
make
make run
```
Or compile manually (example):
```bash
gcc -Wall -Wextra -std=c99 -c src/isa.c src/single_cycle.c src/pipelined.c src/main.c -I src -o build/tmp.o
# Better: use Makefile which handles objects and output to bin/simulator.exe
```
The binary is produced at `bin/simulator.exe` and runs all three programs on both cores, printing state and statistics.

---

## 4. ISA — Bit‑Level Specification

Architecture characteristics:
- 16‑bit instruction width; 16‑bit data path.
- 16 general‑purpose registers (R0–R15).
- 256‑byte data memory (byte‑addressed; simple array in simulator).
- 16 sensor inputs and 16 actuator outputs (each 8‑bit value).

Instruction formats (from [docs/ISA_Specification.md](ISA_Specification.md)):

R‑type (register operations):
```
 15  14  13  12 | 11  10   9   8 |  7   6   5   4 |  3   2   1   0
+---------------+----------------+----------------+----------------+
|    Opcode     |      Rs        |      Rt        |      Rd        |
+---------------+----------------+----------------+----------------+
```
Used by: `CMPTHR`, `ADD`, `SUB`.

I‑type (immediates and I/O/branch):
```
 15  14  13  12 | 11  10   9   8 |  7   6   5   4   3   2   1   0
+---------------+----------------+---------------------------------+
|    Opcode     |      Rd        |          Immediate              |
+---------------+----------------+---------------------------------+
```
Used by: `READSENS`, `WRTACT`, `SETTHR`, `BZ`.

Opcodes (4‑bit):
- 0000 `READSENS` — Rd ← Sensor[Imm]
- 0001 `WRTACT` — Actuator[Imm] ← Rd
- 0010 `SETTHR` — Rd ← SignExtend(Imm)
- 0011 `CMPTHR` — Rd ← (Rs < Rt) ? 1 : 0
- 0100 `ADD` — Rd ← Rs + Rt
- 0101 `SUB` — Rd ← Rs − Rt
- 0110 `BZ` — if Rd == 0 then PC ← PC + 1 + SignExtend(Imm)
- 1111 `NOP` — no operation

Bit‑accurate examples:
- `ADD R5, R1, R2` → binary `0100 0001 0010 0101` → 0x4125
- `READSENS R1, 5` → binary `0000 0001 0000 0101` → 0x0105
- `BZ R3, -6` → binary `0110 0011 1111 1010` → 0x63FA

Encoding/decoding implementation: [src/isa.c](../src/isa.c), interface in [src/isa.h](../src/isa.h).

---

## 5. Architectural State and Memory Map

Both cores model the same architectural state:
- Register file: `uint16_t registers[16]`.
- Data memory: `uint8_t memory[256]`.
- I/O:
  - Sensors: `uint8_t sensor_input[16]` (IDs 0–15).
  - Actuators: `uint8_t actuator_output[16]` (IDs 0–15).
- Instruction memory: up to 256 instructions (`uint16_t instruction_memory[256]`).
- Program counter: `uint16_t pc` (index into instruction memory).

I/O semantics (modeled memory‑mapped style):
- READ: `READSENS Rd, i` reads `sensor_input[i & 0xF]` into Rd.
- WRITE: `WRTACT Rd, i` writes low 8 bits of Rd to `actuator_output[i & 0xF]`.

Sign extension helper: `sign_extend_8bit()` in [src/isa.c](../src/isa.c) applies two’s‑complement on 8‑bit immediates for `SETTHR` and branch offsets in `BZ`.

---

## 6. Single‑Cycle Core (Functional Model)

Files: [src/single_cycle.h](../src/single_cycle.h), [src/single_cycle.c](../src/single_cycle.c)

- One instruction completes all five conceptual stages within a single cycle:
  IF → ID → EX → MEM → WB.
- CPI ≈ 1.0 by design; clock period is bounded by slowest instruction (not modeled here).
- Control flow:
  - Fetch at `pc`. `NOP (0xF000)` or `0x0000` marks program end.
  - Decode via `decode_instruction()`.
  - Execute opcode behavior:
    - `READSENS`: reads `sensor_input[imm & 0xF]` into Rd.
    - `WRTACT`: writes `registers[Rd] & 0xFF` to selected actuator.
    - `SETTHR`: writes sign‑extended imm to Rd.
    - `CMPTHR`, `ADD`, `SUB`: ALU to Rd.
    - `BZ`: if `registers[Rd] == 0`, `pc ← pc + 1 + offset` (offset is 8‑bit signed).
  - If no taken branch, increment `pc`.
  - Update statistics: `cycle_count++`, `instr_count++`.

Key routines:
- `execute_single_cycle()` implements the whole instruction lifecycle per cycle.
- `run_single_cycle()` runs until halt or max cycles, prints state and stats.

---

## 7. 5‑Stage Pipelined Core

Files: [src/pipelined.h](../src/pipelined.h), [src/pipelined.c](../src/pipelined.c)

### 7.1 Stages and Pipeline Registers

- Stages: IF, ID, EX, MEM, WB.
- Pipeline registers:
  - IF/ID: `{instruction, pc, valid}`
  - ID/EX: `{instr, pc, rs_value, rt_value, rd_value, valid}`
  - EX/MEM: `{instr, alu_result, rt_value, rd_value, valid}`
  - MEM/WB: `{instr, result, valid}`

Execution order per cycle: WB → MEM → EX → ID → (flush) → IF. See `cycle_pipelined()`.

Program termination: IF checks for `0xF000` or `0x0000` and sets `halted` (pipeline drains afterwards).

### 7.2 Data Path per Instruction

- `READSENS Rd, i`:
  - EX computes address/index = sign‑extended imm.
  - MEM reads `sensor_input[index & 0xF]` → result.
  - WB writes result to Rd.
- `WRTACT Rd, i`:
  - ID reads `Rd` value into `id_ex.rd_value` (with forwarding if needed).
  - EX passes imm (actuator index) and captured `rd_value`.
  - MEM writes `rd_value & 0xFF` into `actuator_output[index & 0xF]`.
  - No WB.
- `SETTHR Rd, imm`:
  - EX sign‑extends imm → result.
  - WB writes to Rd.
- `CMPTHR/ADD/SUB`:
  - ID reads operand register values with forwarding.
  - EX computes ALU result → MEM passes through → WB writes to Rd.
- `BZ Rd, off`:
  - ID captures `Rd` (with forwarding).
  - EX evaluates condition; if zero, sets `pc = id_ex.pc + 1 + offset` and asserts `flush`.
  - No MEM/WB write.

### 7.3 Hazard Handling

- Forwarding (implemented): in `stage_decode()`
  - From EX/MEM to ID/EX for R‑type and `SETTHR` producers.
  - From MEM/WB to ID/EX (includes `READSENS` results).
  - For I‑type readers (`WRTACT`, `BZ`), `rd_value` is also forwarded from EX/MEM and MEM/WB.
- Control hazards (implemented): in `stage_execute()` for `BZ`
  - On taken branch: compute new `pc`, set `flush = true`, increment `control_hazards`.
  - `cycle_pipelined()` clears IF/ID when `flush` is set (discard misfetched instruction).
- Stalling (framework stubbed):
  - Function `detect_hazards()` identifies simple RAW hazards (ID consumes what prior EX will produce), increments `data_hazards`.
  - Currently `cycle_pipelined()` sets `stall = false` (no actual stall insertion). Forwarding covers most near hazards; a few corner cases could require a single‑cycle stall if forwarding source isn’t available yet.

Statistics tracked: `cycle_count`, `instr_count` (completed non‑NOP), `stall_count`, `data_hazards`, `control_hazards`.

---

## 8. Sensor Data and Actuator Workflow

Where sensor data comes from:
- Test scaffolding seeds inputs before run:
  - Program 1: `sensor_input[0]=10, [1]=20, [2]=5` in `setup_test_data_prog1()`.
  - Program 2: `sensor_input[0]=5` in `setup_test_data_prog2()`.
  - Program 3: register inputs are preloaded (`R1=15`, `R2=10`) in `setup_test_data_prog3()`.
- During execution, the instruction `READSENS Rd, i` reads `sensor_input[i & 0xF]`.
- `WRTACT Rd, i` writes `registers[Rd] & 0xFF` to `actuator_output[i & 0xF]`.

I/O timing by core:
- Single‑cycle: READ and WRITE complete in the same cycle as the instruction.
- Pipelined: READ completes in MEM stage (then WB), WRITE completes in MEM stage.

---

## 9. Programs and Walkthroughs

Programs are provided as encoded arrays in [src/main.c](../src/main.c) and explained in [programs/](../programs) and [DEMO.md](../DEMO.md).

### 9.1 Program 1 — A + B − C

Assembly:
```
READSENS R1, 0
READSENS R2, 1
READSENS R3, 2
ADD      R4, R1, R2
SUB      R5, R4, R3
WRTACT   R5, 3
NOP
```
Inputs: A=10, B=20, C=5 → Output actuator[3]=25.

Pipeline note: forwarding suffices for `ADD` and `SUB` dependencies; minimal hazards.

### 9.2 Program 2 — Countdown Loop

Key pattern: dependent updates to `R1` within a loop and conditional branches. Exposes both data and control hazards; forwarding reduces RAW stalls; branch flush costs a cycle when taken.

Expected actuator[1] sequence: 5, 4, 3, 2, 1, 0.

### 9.3 Program 3 — Threshold Function THRESH(x, T)

Computes `R0 = (R1 >= R2) ? R1 : 0` using `CMPTHR` + conditional branches. Shows a back‑to‑back dependency (`BZ` immediately uses `R3` from `CMPTHR`), covered by forwarding.

---

## 10. Single‑Cycle vs Pipelined — Conceptual Comparison

- Single‑cycle:
  - Pros: simple timing, CPI ≈ 1.0, no hazards.
  - Cons: long clock period (dominated by slowest instruction), no overlap.
- Pipelined (5‑stage):
  - Pros: overlapped execution, higher throughput on long programs.
  - Cons: hazards (RAW, control) require forwarding/flush; pipeline fill/drain overhead can dominate on very short programs.

CPI intuition in this simulator:
- Short programs (our demos) can show higher CPI on the pipeline due to startup/drain and branch penalties. Real benefits appear on longer streams with few hazards.

---

## 11. Hazard Taxonomy and Handling (Implemented)

- RAW (Read‑After‑Write): occurs when an instruction needs a register value that a prior instruction has not yet written back.
  - Solution: Forward from later pipeline registers.
    - EX/MEM → ID/EX forwarding for producers: `ADD`, `SUB`, `CMPTHR`, `SETTHR`.
    - MEM/WB → ID/EX forwarding for the same, plus `READSENS` (value ready only after MEM).
    - Special handling for I‑type readers `WRTACT` and `BZ` that read Rd: forward into `id_ex.rd_value`.
  - Residual cases: If a consumer needs a value before any forwarding source has produced it (rare with this ISA), a one‑cycle stall would be inserted. The framework provides `detect_hazards()` but `stall` isn’t asserted yet.

- Control hazards (branches): `BZ` resolves in EX stage.
  - On taken branch, set `pc = target`, mark `flush` to clear IF/ID, and increment `control_hazards`.
  - Penalty: 1 cycle flush per taken branch (plus lost overlap).

- Structural hazards: none (modeled functional resources don’t conflict in this software simulator).

---

## 12. Performance Metrics Produced

Both cores print:
- Total cycles, total completed instructions, CPI.

Pipeline additionally tracks:
- Stall cycles (`stall_count`), data hazards count, control hazards count.

Printing routines:
- Single‑cycle: `print_statistics()` in [src/single_cycle.c](../src/single_cycle.c).
- Pipeline: `print_statistics_pipelined()` in [src/pipelined.c](../src/pipelined.c).

---

## 13. End‑to‑End Workflow

1. Choose a program (in `main.c`) — `program1`, `program2`, `program3` arrays contain encoded instructions.
2. Seed sensor inputs or registers (`setup_test_data_*` helpers in `main.c`).
3. Load program into each core’s `instruction_memory`.
4. Run cores:
   - Single‑cycle: repeatedly call `execute_single_cycle()` until halt.
   - Pipeline: repeatedly call `cycle_pipelined()`; each cycle advances all stages.
5. Observe `actuator_output[]`, `registers[]`, and statistics.

---

## 14. Design Rationale and Trade‑offs

- 16‑bit ISA: compact encoding, simpler decode, appropriate for embedded IoT.
- Minimal, domain‑specific instructions: keep hardware simple while covering I/O, arithmetic, and control.
- Pipeline designed for classic 5 stages with straightforward forwarding; no caches or memory stalls modeled for clarity.

Future improvements (from [README.md](../README.md)):
- Add actual stall insertion based on `detect_hazards()`.
- Add more forwarding paths and/or load‑use stall when needed.
- Branch prediction to reduce control penalty.
- Longer benchmarks to showcase pipeline throughput.
- Optional cache and visualization tooling.

---

## 15. Appendix — Key Code References

- Encoding/decoding and names: [src/isa.c](../src/isa.c), [src/isa.h](../src/isa.h)
- Single‑cycle engine: `execute_single_cycle()` and stats in [src/single_cycle.c](../src/single_cycle.c)
- Pipeline stages: `stage_fetch`, `stage_decode` (forwarding), `stage_execute` (ALU, branch + flush), `stage_memory` (I/O), `stage_writeback` in [src/pipelined.c](../src/pipelined.c)
- Hazard detection stub: `detect_hazards()` in [src/pipelined.c](../src/pipelined.c) — currently not asserting `stall` in `cycle_pipelined()`
- Test scaffolding and programs: [src/main.c](../src/main.c); human‑readable variants in [programs/](../programs)

---

## 16. Viva Guide — Likely Questions and Talking Points

- What makes this ISA “IoT‑focused”? Explain `READSENS`/`WRTACT` and small footprint.
- Show R‑type vs I‑type bit fields and walk through encoding an example.
- Difference between single‑cycle and pipelined execution and when pipelining helps vs hurts.
- RAW vs control hazards in this project and how forwarding + flush work.
- Where does sensor data come from and when is it visible to consumers in the pipeline?
- Why branches resolve in EX and what’s the penalty? How would prediction help?
- How would you add a new instruction (e.g., `AND`)? Changes needed in ISA encode/decode and in stage behaviors.
- What would a load‑use hazard look like in this ISA and how to handle it?

---

## 17. Converting to a Word Document (.docx)

Options:
1) Open this Markdown in Word and Save As `.docx` (recent Word versions or via opening an `.html` export).
2) Use Pandoc (recommended if available):
```powershell
# Install (if not installed): winget install --id JohnMacFarlane.Pandoc -e
pandoc docs/Comprehensive_Project_Documentation.md -o docs/Comprehensive_Project_Documentation.docx
```
If you want, I can run the conversion for you and commit the `.docx`.
