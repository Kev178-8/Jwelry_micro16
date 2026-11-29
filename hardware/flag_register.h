#pragma once
#include <systemc.h>

SC_MODULE(FlagRegister) {
    sc_in<bool> clk, rst, enable;
    sc_in<bool> zero_in, carry_in, negative_in;
    sc_out<bool> zero, carry, negative;

    bool zero_reg, carry_reg, negative_reg;

    void tick() {
        if (rst.read()) {
            zero_reg = false;
            carry_reg = false;
            negative_reg = false;
        } else if (enable.read()) {
            zero_reg = zero_in.read();
            carry_reg = carry_in.read();
            negative_reg = negative_in.read();
        }
        zero.write(zero_reg);
        carry.write(carry_reg);
        negative.write(negative_reg);
    }

    SC_CTOR(FlagRegister)
        : zero_reg(false), carry_reg(false), negative_reg(false) {
        SC_METHOD(tick);
        sensitive << clk.pos();
        dont_initialize();
    }
};
