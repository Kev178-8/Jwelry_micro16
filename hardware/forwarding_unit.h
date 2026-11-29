#pragma once
#include <systemc.h>
#include "config.h"

SC_MODULE(ForwardingUnit) {
    sc_in<reg_idx_t> id_ex_rs, id_ex_rd;
    sc_in<reg_idx_t> ex_mem_rd, mem_wb_rd;
    sc_in<bool> ex_mem_we, mem_wb_we, ex_mem_mem_read;
    sc_out<sc_uint<2>> forward_a, forward_b;

    void select() {
        sc_uint<2> fa = 0, fb = 0;
        sc_uint<3> rs = id_ex_rs.read(), rd = id_ex_rd.read();

        if (ex_mem_we.read() && !ex_mem_mem_read.read() &&
            ex_mem_rd.read() == rd) fa = 2;
        else if (mem_wb_we.read() && mem_wb_rd.read() == rd) fa = 1;

        if (ex_mem_we.read() && !ex_mem_mem_read.read() &&
            ex_mem_rd.read() == rs) fb = 2;
        else if (mem_wb_we.read() && mem_wb_rd.read() == rs) fb = 1;

        forward_a.write(fa); forward_b.write(fb);
    }

    SC_CTOR(ForwardingUnit) {
        SC_METHOD(select);
        sensitive << id_ex_rs << id_ex_rd << ex_mem_rd << mem_wb_rd
                  << ex_mem_we << mem_wb_we << ex_mem_mem_read;
    }
};
