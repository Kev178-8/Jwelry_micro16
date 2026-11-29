#pragma once
#include <systemc.h>

// Memoria RAM síncrona de 4096 palabras de 16 bits.
// El diseño Harvard instancia memorias independientes para instrucciones y datos.
SC_MODULE(RAM) {
    sc_in<bool>         clk;
    sc_in<bool>         rst;
    sc_in<bool>         mem_read;
    sc_in<bool>         mem_write;
    sc_in<sc_uint<12>>  addr;
    sc_in<sc_uint<16>>  wdata;
    sc_out<sc_uint<16>> rdata;

    sc_uint<16> ram[4096];

    void write_sync() {
        if (!rst.read()) {
            if (mem_write.read()) {
                unsigned int a = addr.read().to_uint();
                ram[a] = wdata.read();
            }
        }
    }

    void read_async() {
        if (rst.read()) {
            rdata.write(0);
        } else if (mem_read.read()) {
            unsigned int a = addr.read().to_uint();
            rdata.write(ram[a]);
        }
    }

    SC_CTOR(RAM) {
        for (int i = 0; i < 4096; ++i) {
            ram[i] = 0;
        }
        SC_METHOD(write_sync);
        sensitive << clk.pos();
        dont_initialize();

        SC_METHOD(read_async);
        sensitive << mem_read << addr << rst;
    }
};
