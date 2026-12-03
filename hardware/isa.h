#pragma once
#include <systemc.h>
#include "config.h"

// ============================================================
// ISA del microprocesador de 16 bits para Joyería
//
// Formato de instrucción fijo (16 bits):
//   [15:12]  opcode  (4 bits) — tipo de instrucción
//   [11:9]   rd      (3 bits) — registro destino
//   [8:6]    rs      (3 bits) — registro fuente
//   [5:0]    funct   (6 bits) — operación específica / inmediato corto
//
// LDI y TIPO_J son instrucciones de 2 palabras (32 bits en total).
// La unidad de control detecta el tipo y lee la segunda palabra del bus.
// ============================================================

// ---- Tipos de instrucción (opcode, bits [15:12]) ----
const sc_uint<4> TIPO_S     = 0x0;  // Instrucciones de sistema: NOP, HLT
const sc_uint<4> TIPO_LDI   = 0x1;  // Carga inmediata 16 bits (2 palabras)
const sc_uint<4> TIPO_R_MEM = 0x2;  // Acceso a memoria: MOV, LDA, STA
const sc_uint<4> TIPO_R_ALU = 0x3;  // ALU reg-reg: ADD, SUB, AND, OR, XOR, CMP, MUL
const sc_uint<4> TIPO_J     = 0x4;  // Saltos: JMP, JZ, JNC (2 palabras)

// ---- Función para TIPO_S (bits [5:0]) ----
const sc_uint<6> FUNCT_NOP  = 0x00;  // No operación
const sc_uint<6> FUNCT_HLT  = 0x01;  // Detener simulación

// ---- Función para TIPO_R_MEM ----
const sc_uint<6> FUNCT_MOV  = 0x00;  // rd = rs
const sc_uint<6> FUNCT_LDA  = 0x01;  // rd = MEM[rs]
const sc_uint<6> FUNCT_STA  = 0x02;  // MEM[rd] = rs

// ---- Función para TIPO_R_ALU ----
// Mapean directamente a los opcode de la ALU (alu.h)
const sc_uint<6> FUNCT_ADD  = 0x00;  // rd = rd + rs
const sc_uint<6> FUNCT_SUB  = 0x01;  // rd = rd - rs
const sc_uint<6> FUNCT_AND  = 0x02;  // rd = rd & rs
const sc_uint<6> FUNCT_OR   = 0x03;  // rd = rd | rs
const sc_uint<6> FUNCT_XOR  = 0x04;  // rd = rd ^ rs
const sc_uint<6> FUNCT_CMP  = 0x05;  // flags = rd - rs (descarta resultado)
const sc_uint<6> FUNCT_MUL  = 0x06;  // rd = rd * rs (resultado bajo de 16 bits)

// ---- Función para TIPO_J ----
const sc_uint<6> FUNCT_JMP  = 0x00;  // Salto incondicional
const sc_uint<6> FUNCT_JZ   = 0x01;  // Salto si Z=1
const sc_uint<6> FUNCT_JNC  = 0x02;  // Salto si C=0

// ============================================================
// Extracción de campos — inline puras, sin efectos secundarios
// ============================================================
inline sc_uint<4> get_opcode(sc_uint<16> inst) { return inst.range(15, 12); }
inline sc_uint<3> get_rd    (sc_uint<16> inst) { return inst.range(11,  9); }
inline sc_uint<3> get_rs    (sc_uint<16> inst) { return inst.range( 8,  6); }
inline sc_uint<6> get_funct (sc_uint<16> inst) { return inst.range( 5,  0); }

inline const char* instruction_mnemonic(sc_uint<16> inst) {
    sc_uint<4> opcode = get_opcode(inst);
    sc_uint<6> funct = get_funct(inst);

    if (opcode == TIPO_S) {
        if (funct == FUNCT_HLT) return "HLT";
        if (funct == FUNCT_NOP) return "NOP";
    } else if (opcode == TIPO_LDI) {
        return "LDI";
    } else if (opcode == TIPO_R_MEM) {
        if (funct == FUNCT_MOV) return "MOV";
        if (funct == FUNCT_LDA) return "LDA";
        if (funct == FUNCT_STA) return "STA";
    } else if (opcode == TIPO_R_ALU) {
        if (funct == FUNCT_ADD) return "ADD";
        if (funct == FUNCT_SUB) return "SUB";
        if (funct == FUNCT_AND) return "AND";
        if (funct == FUNCT_OR) return "OR";
        if (funct == FUNCT_XOR) return "XOR";
        if (funct == FUNCT_CMP) return "CMP";
        if (funct == FUNCT_MUL) return "MUL";
    } else if (opcode == TIPO_J) {
        if (funct == FUNCT_JMP) return "JMP";
        if (funct == FUNCT_JZ) return "JZ";
        if (funct == FUNCT_JNC) return "JNC";
    }

    return "INVALID";
}

// ============================================================
// Ensamblador mínimo (helpers de construcción de instrucciones)
// Solo para testbenches. No forma parte del hardware.
// ============================================================
inline sc_uint<16> asm_tipo_s(sc_uint<6> funct) {
    return (TIPO_S, sc_uint<3>(0), sc_uint<3>(0), funct);
}
inline sc_uint<16> asm_tipo_ldi(sc_uint<3> rd) {
    return (TIPO_LDI, rd, sc_uint<3>(0), sc_uint<6>(0));
}
inline sc_uint<16> asm_tipo_alu(sc_uint<3> rd, sc_uint<3> rs, sc_uint<6> funct) {
    return (TIPO_R_ALU, rd, rs, funct);
}
inline sc_uint<16> asm_tipo_mem(sc_uint<3> rd, sc_uint<3> rs, sc_uint<6> funct) {
    return (TIPO_R_MEM, rd, rs, funct);
}
inline sc_uint<16> asm_tipo_j(sc_uint<6> funct) {
    return (TIPO_J, sc_uint<3>(0), sc_uint<3>(0), funct);
}
