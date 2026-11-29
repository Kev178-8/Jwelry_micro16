#pragma once
#include <cstdio>
#include <systemc.h>
#include "config.h"
#include "full_adder.h"

// Sumador de 16 bits por acarreo en cadena (16 instancias de FullAdder)
SC_MODULE(Adder16) {
    sc_in<sc_uint<16>>  a;
    sc_in<sc_uint<16>>  b;
    sc_in<bool>         cin;
    sc_out<sc_uint<16>> sum;
    sc_out<bool>        cout;

    sc_signal<bool> a_bit[DATA_W];
    sc_signal<bool> b_bit[DATA_W];
    sc_signal<bool> sum_bit[DATA_W];
    sc_signal<bool> carry[DATA_W - 1];

    FullAdder* fa[DATA_W];

    void split_inputs() {
        sc_uint<16> a_val = a.read();
        sc_uint<16> b_val = b.read();
        for (int i = 0; i < DATA_W; ++i) {
            a_bit[i].write(a_val[i]);
            b_bit[i].write(b_val[i]);
        }
    }

    void merge_outputs() {
        sc_uint<16> res = 0;
        for (int i = 0; i < DATA_W; ++i) {
            res[i] = sum_bit[i].read();
        }
        sum.write(res);
    }

    SC_CTOR(Adder16) {
        for (int i = 0; i < DATA_W; ++i) {
            char name[16];
            std::snprintf(name, sizeof(name), "fa_%d", i);
            fa[i] = new FullAdder(name);
            fa[i]->a(a_bit[i]);
            fa[i]->b(b_bit[i]);
            fa[i]->sum(sum_bit[i]);

            if (i == 0) {
                fa[i]->cin(cin);
            } else {
                fa[i]->cin(carry[i - 1]);
            }

            if (i == DATA_W - 1) {
                fa[i]->cout(cout);
            } else {
                fa[i]->cout(carry[i]);
            }
        }

        SC_METHOD(split_inputs);
        sensitive << a << b;

        SC_METHOD(merge_outputs);
        for (int i = 0; i < DATA_W; ++i) {
            sensitive << sum_bit[i];
        }
    }

    ~Adder16() {
        for (int i = 0; i < DATA_W; ++i) {
            delete fa[i];
        }
    }
};
