; Demuestra todas las instrucciones disponibles en la ISA del ensamblador.
; R3 termina con 80; DMEM[0x100] queda con 21; R7 permanece en 0.

.org 0x400
NOP

LDI R0, 0x0100
LDI R1, 21
STA R0, R1
LDA R2, R0
MOV R3, R2

LDI R4, 5
ADD R3, R4
SUB R3, R4
AND R3, R1
OR R3, R4
XOR R3, R4
MUL R3, R4

CMP R3, R3
JZ equal_values
LDI R7, 0xDEAD

equal_values:
LDI R5, 10
CMP R3, R5
JNC no_borrow
LDI R7, 0xBEEF

no_borrow:
JMP finished
LDI R7, 0xCAFE

finished:
HLT
