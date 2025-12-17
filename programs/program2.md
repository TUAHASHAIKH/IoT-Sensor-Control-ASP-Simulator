# Program 2: Countdown Loop

## Assembly Code
```assembly
; Count down from N to 0
READSENS R1, 0       ; Load N from sensor
SETTHR   R2, 0       ; Threshold = 0
SETTHR   R4, 1       ; Constant 1 for decrement

LOOP:
CMPTHR   R3, R1, R2  ; Compare R1 < 0
BZ       R3, END     ; If R1 < 0 then exit loop
WRTACT   R1, 1       ; Output current value to actuator
SUB      R1, R1, R4  ; Decrement R1 by 1
BZ       R3, LOOP    ; Loop back
END:
NOP                  ; End of program
```

## Binary Encoding
| Instruction | Binary (16-bit) | Hex   |
|-------------|----------------|-------|
| READSENS R1, 0 | 0000 0001 0000 0000 | 0x0100 |
| SETTHR R2, 0   | 0010 0010 0000 0000 | 0x0200 |
| SETTHR R4, 1   | 0010 0100 0000 0001 | 0x0401 |
| CMPTHR R3, R1, R2 | 0011 0001 0010 0011 | 0x3123 |
| BZ R3, END (+5)   | 0110 0011 0000 0101 | 0x6305 |
| WRTACT R1, 1      | 0001 0001 0000 0001 | 0x1101 |
| SUB R1, R1, R4    | 0101 0001 0100 0001 | 0x5114 |
| BZ R3, LOOP (-6)  | 0110 0011 1111 1010 | 0x63FA |
| NOP               | 1111 0000 0000 0000 | 0xF000 |

## Test Data
- Sensor[0] (N) = 5

## Expected Result
- Actuator[1] outputs: 5, 4, 3, 2, 1, 0
- Final R1 value: -1 or 0 (depending on loop exit)

## Pipeline Behavior
- **Data hazards**: R1 updated in loop (RAW dependency)
- **Control hazards**: BZ causes pipeline flush on taken branch
- Expected stalls per iteration: 1-2
- Expected CPI: ~1.5-2.0 (due to hazards)
