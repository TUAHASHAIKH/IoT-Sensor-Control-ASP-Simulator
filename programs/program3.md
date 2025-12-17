# Program 3: Threshold Function

## Assembly Code
```assembly
; Function: THRESH(x, T)
; Returns x if x >= T, else returns 0
; Input: R1 = x, R2 = T
; Output: R0 = result

CMPTHR   R3, R2, R1    ; Compare T < x (result in R3)
BZ       R3, RETURN0   ; If x < T, go to RETURN0
ADD      R0, R1, R0    ; x >= T: R0 = x
BZ       R3, END_FUNC  ; Jump to end
RETURN0:
SETTHR   R0, 0         ; x < T: R0 = 0
END_FUNC:
NOP                    ; End of function
```

## Binary Encoding
| Instruction | Binary (16-bit) | Hex   |
|-------------|----------------|-------|
| CMPTHR R3, R2, R1 | 0011 0010 0001 0011 | 0x3213 |
| BZ R3, RETURN0 (+2) | 0110 0011 0000 0010 | 0x6302 |
| ADD R0, R1, R0     | 0100 0001 0000 0000 | 0x4100 |
| BZ R3, END (+1)    | 0110 0011 0000 0001 | 0x6301 |
| SETTHR R0, 0       | 0010 0000 0000 0000 | 0x0200 |
| NOP                | 1111 0000 0000 0000 | 0xF000 |

## Test Cases

### Test 1: x >= T
- R1 (x) = 15
- R2 (T) = 10
- Expected R0 = 15

### Test 2: x < T
- R1 (x) = 5
- R2 (T) = 10
- Expected R0 = 0

### Test 3: x == T
- R1 (x) = 10
- R2 (T) = 10
- Expected R0 = 10

## Pipeline Behavior
- **Data hazard**: R3 produced by CMPTHR, used by BZ (immediate next)
- **Control hazard**: Conditional branch
- Expected stalls: 1-2 (for R3 dependency)
- Expected CPI: ~1.3-1.5
