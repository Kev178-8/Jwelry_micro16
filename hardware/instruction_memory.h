#pragma once
#include <systemc.h>

SC_MODULE(InstructionMemory) {
    sc_in<bool> clk, rst;
    sc_in<bool> read_a, read_b, write_en;
    sc_in<sc_uint<12>> addr_a, addr_b;
    sc_in<sc_uint<16>> write_data;
    sc_out<sc_uint<16>> data_a, data_b;

    sc_uint<16> ram[4096];

    void read_ports() {
        if (rst.read()) {
            data_a.write(0);
            data_b.write(0);
        } else {
            if (read_a.read()) data_a.write(ram[addr_a.read().to_uint()]);
            if (read_b.read()) data_b.write(ram[addr_b.read().to_uint()]);
        }
    }

    void write_sync() {
        if (!rst.read() && write_en.read())
            ram[addr_a.read().to_uint()] = write_data.read();
    }

    SC_CTOR(InstructionMemory) {
        for (unsigned int i = 0; i < 4096; ++i) ram[i] = 0;
        SC_METHOD(read_ports);
        sensitive << read_a << read_b << addr_a << addr_b << rst;
        SC_METHOD(write_sync);
        sensitive << clk.pos();
        dont_initialize();
    }
};
