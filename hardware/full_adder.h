#pragma once
#include <systemc.h>

// Sumador completo de 1 bit con compuertas lógicas puras
SC_MODULE(FullAdder) {
    sc_in<bool>  a;
    sc_in<bool>  b;
    sc_in<bool>  cin;
    sc_out<bool> sum;
    sc_out<bool> cout;

    void compute() {
        bool a_val = a.read();
        bool b_val = b.read();
        bool c_val = cin.read();
        bool axorb = a_val ^ b_val;

        sum.write(axorb ^ c_val);
        cout.write((a_val & b_val) | (c_val & axorb));
    }

    SC_CTOR(FullAdder) {
        SC_METHOD(compute);
        sensitive << a << b << cin;
    }
};
