#pragma once
#include <systemc.h>
#include "config.h"

// Banco de 8 registros (R0-R7): lectura combinacional y escritura en negedge.
SC_MODULE(RegisterBank) {
    sc_in<bool>         clk;
    sc_in<bool>         rst;
    sc_in<bool>         wr_en;
    sc_in<sc_uint<3>>   rd_idx1;
    sc_in<sc_uint<3>>   rd_idx2;
    sc_in<sc_uint<3>>   wr_idx;
    sc_in<sc_uint<16>>  wr_data;
    sc_out<sc_uint<16>> rd_data1;
    sc_out<sc_uint<16>> rd_data2;

    sc_signal<sc_uint<16>> reg_q[NUM_REGS];

    void write_negedge() {
        if (rst.read()) {
            for (unsigned int i = 0; i < NUM_REGS; ++i) reg_q[i].write(0);
        } else if (wr_en.read()) {
            unsigned int widx = wr_idx.read().to_uint();
            if (widx < NUM_REGS) reg_q[widx].write(wr_data.read());
        }
    }

    void read_async() {
        rd_data1.write(reg_q[rd_idx1.read().to_uint()].read());
        rd_data2.write(reg_q[rd_idx2.read().to_uint()].read());
    }

    SC_CTOR(RegisterBank) {
        for (unsigned int i = 0; i < NUM_REGS; ++i) {
            reg_q[i].write(0);
        }

        SC_METHOD(write_negedge);
        sensitive << clk.neg();
        dont_initialize();

        SC_METHOD(read_async);
        sensitive << rd_idx1 << rd_idx2 << clk.neg();
        for (unsigned int i = 0; i < NUM_REGS; ++i) sensitive << reg_q[i];
    }
};
