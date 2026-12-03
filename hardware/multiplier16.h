#pragma once
#include <cstdio>
#include <systemc.h>
#include "full_adder.h"

SC_MODULE(AndGate) {
    sc_in<bool> a;
    sc_in<bool> b;
    sc_out<bool> result;

    void compute() {
        result.write(a.read() & b.read());
    }

    SC_CTOR(AndGate) {
        SC_METHOD(compute);
        sensitive << a << b;
    }
};

SC_MODULE(RippleAdder32) {
    sc_in<sc_uint<32>> a;
    sc_in<sc_uint<32>> b;
    sc_in<bool> cin;
    sc_out<sc_uint<32>> sum;
    sc_out<bool> cout;

    sc_signal<bool> a_bit[32];
    sc_signal<bool> b_bit[32];
    sc_signal<bool> sum_bit[32];
    sc_signal<bool> carry[31];
    FullAdder* adders[32];

    void split_inputs() {
        const sc_uint<32> a_value = a.read();
        const sc_uint<32> b_value = b.read();
        for (int i = 0; i < 32; ++i) {
            a_bit[i].write(a_value[i]);
            b_bit[i].write(b_value[i]);
        }
    }

    void merge_outputs() {
        sc_uint<32> result = 0;
        for (int i = 0; i < 32; ++i) {
            result[i] = sum_bit[i].read();
        }
        sum.write(result);
    }

    SC_CTOR(RippleAdder32) {
        for (int i = 0; i < 32; ++i) {
            char name[16];
            std::snprintf(name, sizeof(name), "fa_%d", i);
            adders[i] = new FullAdder(name);
            adders[i]->a(a_bit[i]);
            adders[i]->b(b_bit[i]);
            adders[i]->sum(sum_bit[i]);
            if (i == 0) {
                adders[i]->cin(cin);
            } else {
                adders[i]->cin(carry[i - 1]);
            }
            if (i == 31) {
                adders[i]->cout(cout);
            } else {
                adders[i]->cout(carry[i]);
            }
        }

        SC_METHOD(split_inputs);
        sensitive << a << b;

        SC_METHOD(merge_outputs);
        for (int i = 0; i < 32; ++i) {
            sensitive << sum_bit[i];
        }
    }

    ~RippleAdder32() {
        for (int i = 0; i < 32; ++i) {
            delete adders[i];
        }
    }
};

SC_MODULE(Multiplier16) {
    sc_in<sc_uint<16>> a;
    sc_in<sc_uint<16>> b;
    sc_out<sc_uint<32>> product;

    sc_signal<bool> a_bit[16];
    sc_signal<bool> b_bit[16];
    sc_signal<bool> partial_product[16][16];
    sc_signal<bool> zero_cin;
    sc_signal<bool> unused_carry[15];
    sc_signal<sc_uint<32>> partial_row[16];
    sc_signal<sc_uint<32>> accumulated[14];

    AndGate* and_gates[16][16];
    RippleAdder32* row_adders[15];

    void split_operands() {
        const sc_uint<16> a_value = a.read();
        const sc_uint<16> b_value = b.read();
        for (int i = 0; i < 16; ++i) {
            a_bit[i].write(a_value[i]);
            b_bit[i].write(b_value[i]);
        }
    }

    void assemble_partial_rows() {
        for (int row = 0; row < 16; ++row) {
            sc_uint<32> value = 0;
            for (int bit = 0; bit < 16; ++bit) {
                value[row + bit] = partial_product[row][bit].read();
            }
            partial_row[row].write(value);
        }
    }

    SC_CTOR(Multiplier16) {
        for (int row = 0; row < 16; ++row) {
            for (int bit = 0; bit < 16; ++bit) {
                char name[24];
                std::snprintf(name, sizeof(name), "and_%d_%d", row, bit);
                and_gates[row][bit] = new AndGate(name);
                and_gates[row][bit]->a(a_bit[bit]);
                and_gates[row][bit]->b(b_bit[row]);
                and_gates[row][bit]->result(partial_product[row][bit]);
            }
        }

        for (int row = 1; row < 16; ++row) {
            char name[24];
            std::snprintf(name, sizeof(name), "row_adder_%d", row);
            row_adders[row - 1] = new RippleAdder32(name);
            if (row == 1) {
                row_adders[row - 1]->a(partial_row[0]);
            } else {
                row_adders[row - 1]->a(accumulated[row - 2]);
            }
            row_adders[row - 1]->b(partial_row[row]);
            row_adders[row - 1]->cin(zero_cin);
            if (row == 15) {
                row_adders[row - 1]->sum(product);
            } else {
                row_adders[row - 1]->sum(accumulated[row - 1]);
            }
            row_adders[row - 1]->cout(unused_carry[row - 1]);
        }

        SC_METHOD(split_operands);
        sensitive << a << b;

        SC_METHOD(assemble_partial_rows);
        for (int row = 0; row < 16; ++row) {
            for (int bit = 0; bit < 16; ++bit) {
                sensitive << partial_product[row][bit];
            }
        }
    }

    ~Multiplier16() {
        for (int row = 0; row < 16; ++row) {
            for (int bit = 0; bit < 16; ++bit) {
                delete and_gates[row][bit];
            }
        }
        for (int row = 0; row < 15; ++row) {
            delete row_adders[row];
        }
    }
};
