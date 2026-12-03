#include <iomanip>
#include <iostream>
#include <systemc.h>
#include "alu.h"

int sc_main(int argc, char* argv[]) {
    (void)argc; (void)argv;

    sc_signal<sc_uint<16>> a("a");
    sc_signal<sc_uint<16>> b("b");
    sc_signal<sc_uint<4>>  alu_op("alu_op");
    sc_signal<sc_uint<16>> result("result");
    sc_signal<bool>        zero("zero");
    sc_signal<bool>        negative("negative");
    sc_signal<bool>        carry("carry");

    ALU dut("alu");
    dut.a(a); dut.b(b); dut.alu_op(alu_op);
    dut.result(result); dut.zero(zero);
    dut.negative(negative); dut.carry(carry);

    sc_trace_file* tf = sc_create_vcd_trace_file("test_alu");
    tf->set_time_unit(1, SC_NS);
    sc_trace(tf, a,        "a");
    sc_trace(tf, b,        "b");
    sc_trace(tf, alu_op,   "alu_op");
    sc_trace(tf, result,   "result");
    sc_trace(tf, zero,     "zero");
    sc_trace(tf, negative, "negative");
    sc_trace(tf, carry,    "carry");

    struct TestCase {
        unsigned int a_val;
        unsigned int b_val;
        unsigned int op;
        unsigned int exp_result;
        bool         exp_zero;
        bool         exp_neg;
        bool         exp_carry;
        const char*  label;
    };

    // SUB: carry=1 indica borrow/underflow (A < B sin signo)
    // NOT: ignora b
    const TestCase cases[] = {
        { 10,     5,    0,     15, false, false, false, "ADD  10+5"              },
        {  5,    10,    1,  65531, false, true,  true,  "SUB  5-10 (underflow)"  },
        { 0xAAAA, 0x5555, 2, 0x0000, true,  false, false, "AND  0xAAAA&0x5555"  },
        { 0xAAAA, 0x5555, 3, 0xFFFF, false, true,  false, "OR   0xAAAA|0x5555"  },
        { 0xAAAA, 0x5555, 4, 0xFFFF, false, true,  false, "XOR  0xAAAA^0x5555"  },
        { 0x0000, 0x0000, 5, 0xFFFF, false, true,  false, "NOT  ~0x0000"        },
        {     6,     7,    6,     42, false, false, false, "MUL  6*7"             },
        { 0xFFFF, 2,      6, 0xFFFE, false, true,  true,  "MUL  overflow"        },
        { 0xFFFF, 0xFFFF, 6, 0x0001, false, false, true, "MUL  maximum operands" },
    };

    int failures = 0;
    const int NUM = sizeof(cases) / sizeof(cases[0]);

    for (int i = 0; i < NUM; ++i) {
        a.write(cases[i].a_val);
        b.write(cases[i].b_val);
        alu_op.write(cases[i].op);
        sc_start(1, SC_NS);   // propaga deltas combinacionales

        unsigned int got_res  = result.read().to_uint();
        bool         got_zero = zero.read();
        bool         got_neg  = negative.read();
        bool         got_car  = carry.read();

        bool ok = (got_res  == cases[i].exp_result) &&
                  (got_zero == cases[i].exp_zero)   &&
                  (got_neg  == cases[i].exp_neg)    &&
                  (got_car  == cases[i].exp_carry);

        std::cout << "Caso " << (i + 1) << " (" << cases[i].label << "): "
                  << "result=0x" << std::hex << std::uppercase
                  << std::setw(4) << std::setfill('0') << got_res << std::dec
                  << " z=" << got_zero
                  << " n=" << got_neg
                  << " c=" << got_car
                  << " | " << (ok ? "PASS" : "FAIL") << "\n";

        if (!ok) {
            std::cout << "   ESPERADO: result=0x"
                      << std::hex << std::uppercase
                      << std::setw(4) << std::setfill('0')
                      << cases[i].exp_result << std::dec
                      << " z=" << cases[i].exp_zero
                      << " n=" << cases[i].exp_neg
                      << " c=" << cases[i].exp_carry << "\n";
            ++failures;
        }
    }

    sc_close_vcd_trace_file(tf);
    return (failures == 0) ? 0 : 1;
}
