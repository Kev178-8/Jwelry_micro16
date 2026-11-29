#pragma once
#include <systemc.h>
#include "config.h"

SC_MODULE(BranchPredictor) {
    sc_in<bool> clk, rst;
    sc_in<addr_t> fetch_pc, resolved_pc;
    sc_in<bool> fetch_is_branch, resolved_valid, resolved_taken, resolved_predicted;
    sc_out<bool> fetch_predicted, flush;

    bool table[4096];

    void predict() {
        unsigned int index = fetch_pc.read().to_uint();
        fetch_predicted.write(fetch_is_branch.read() && table[index]);
    }

    void resolve() {
        flush.write(resolved_valid.read() &&
                    (resolved_taken.read() != resolved_predicted.read()));
    }

    void update() {
        if (rst.read()) {
            for (unsigned int i = 0; i < 4096; ++i) table[i] = false;
        } else if (resolved_valid.read()) {
            table[resolved_pc.read().to_uint()] = resolved_taken.read();
        }
    }

    SC_CTOR(BranchPredictor) {
        for (unsigned int i = 0; i < 4096; ++i) table[i] = false;
        SC_METHOD(predict);
        sensitive << fetch_pc << fetch_is_branch;
        SC_METHOD(resolve);
        sensitive << resolved_valid << resolved_taken << resolved_predicted;
        SC_METHOD(update);
        sensitive << clk.pos();
        dont_initialize();
    }
};
