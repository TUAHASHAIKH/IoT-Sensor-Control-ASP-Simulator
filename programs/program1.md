# Program 1: Basic Arithmetic (A + B - C)

## Assembly Code
```assembly
; Compute A + B - C and output to actuator
READSENS R1, 0      ; Load sensor value A into R1
READSENS R2, 1      ; Load sensor value B into R2
READSENS R3, 2      ; Load sensor value C into R3
ADD      R4, R1, R2 ; R4 = A + B
SUB      R5, R4, R3 ; R5 = (A + B) - C
WRTACT   R5, 3      ; Write result to actuator ID 3
NOP                 ; End of program
```

## Binary Encoding
| Instruction | Binary (16-bit) | Hex   |
|-------------|----------------|-------|
| READSENS R1, 0 | 0000 0001 0000 0000 | 0x0100 |
| READSENS R2, 1 | 0000 0010 0001 0000 | 0x0210 |
| READSENS R3, 2 | 0000 0011 0010 0000 | 0x0320 |
| ADD R4, R1, R2 | 0100 0001 0010 0100 | 0x4124 |
| SUB R5, R4, R3 | 0101 0100 0011 0101 | 0x5435 |
| WRTACT R5, 3   | 0001 0101 0000 0011 | 0x1503 |
| NOP            | 1111 0000 0000 0000 | 0xF000 |

## Test Data
- Sensor[0] (A) = 10
- Sensor[1] (B) = 20
- Sensor[2] (C) = 5

## Expected Result
- Actuator[3] = 25 (10 + 20 - 5)

## Pipeline Behavior
- No data hazards (dependencies resolved by distance)
- No control hazards (no branches)
- Expected CPI: ~1.0 (ideal pipelined execution)
