#pragma once
#include <systemc.h>

// Anchos de la arquitectura (NO CAMBIAR)
const int DATA_W = 16;
const int ADDR_W = 12;
const int INST_W = 16;
const int NUM_REGS = 8;

// Tipos derivados para todo el proyecto
typedef sc_uint<DATA_W> data_t;
typedef sc_uint<ADDR_W> addr_t;
typedef sc_uint<INST_W> inst_t;
typedef sc_uint<3>      reg_idx_t;
typedef sc_uint<4>      opcode_t;
