#pragma once
#include <systemc.h>
#include "config.h"
#include "isa.h"

SC_MODULE(HazardUnit) {
    sc_in<bool> ex_mem_read;
    sc_in<reg_idx_t> ex_rd;
    sc_in<opcode_t> id_opcode;
    sc_in<reg_idx_t> id_rd, id_rs;
    sc_out<bool> stall;

    void detect() {
        bool found = ex_mem_read.read() &&
                     ex_rd.read() != 0 &&
                     ((id_opcode.read() == TIPO_R_ALU ||
                       id_opcode.read() == TIPO_R_MEM ||
                       id_opcode.read() == TIPO_LDI) &&
                      (ex_rd.read() == id_rd.read() ||
                       ex_rd.read() == id_rs.read()));
        stall.write(found);
    }

    SC_CTOR(HazardUnit) {
        SC_METHOD(detect);
        sensitive << ex_mem_read << ex_rd << id_opcode << id_rd << id_rs;
    }
};
