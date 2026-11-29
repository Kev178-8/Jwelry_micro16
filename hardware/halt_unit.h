#pragma once
#include <systemc.h>
#include "config.h"
#include "isa.h"

SC_MODULE(HaltUnit) {
    sc_in<bool> clk, rst, valid;
    sc_in<inst_t> instruction;
    sc_out<bool> halt_request, halted;

    bool halted_reg;

    void detect() {
        bool is_hlt = valid.read() &&
                      get_opcode(instruction.read()) == TIPO_S &&
                      get_funct(instruction.read()) == FUNCT_HLT;
        halt_request.write(halted_reg || is_hlt);
    }

    void tick() {
        if (rst.read()) {
            halted_reg = false;
        } else if (valid.read() &&
                   get_opcode(instruction.read()) == TIPO_S &&
                   get_funct(instruction.read()) == FUNCT_HLT) {
            halted_reg = true;
        }
        halted.write(halted_reg);
    }

    SC_CTOR(HaltUnit) : halted_reg(false) {
        SC_METHOD(detect);
        sensitive << valid << instruction << halted;
        SC_METHOD(tick);
        sensitive << clk.pos();
        dont_initialize();
    }
};
