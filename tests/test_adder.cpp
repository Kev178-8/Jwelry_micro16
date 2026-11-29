#include <iostream>
#include <systemc.h>
#include "adder16.h"

int sc_main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;

    sc_signal<sc_uint<16>> a("a");
    sc_signal<sc_uint<16>> b("b");
    sc_signal<bool>        cin("cin");
    sc_signal<sc_uint<16>> sum("sum");
    sc_signal<bool>        cout_sig("cout");

    Adder16 dut("adder16");
    dut.a(a);
    dut.b(b);
    dut.cin(cin);
    dut.sum(sum);
    dut.cout(cout_sig);

    sc_trace_file* tf = sc_create_vcd_trace_file("test_adder");
    tf->set_time_unit(1, SC_NS);
    sc_trace(tf, a,        "a");
    sc_trace(tf, b,        "b");
    sc_trace(tf, cin,      "cin");
    sc_trace(tf, sum,      "sum");
    sc_trace(tf, cout_sig, "cout");

    struct TestCase {
        unsigned int a;
        unsigned int b;
        bool         cin;
        unsigned int exp_sum;
        bool         exp_cout;
    };

    const TestCase cases[] = {
        {     0,     0, false,     0, false },
        {     1,     1, false,     2, false },
        {   255,     1, false,   256, false },
        { 30000, 25000, false, 55000, false },
        { 65535,     1, false,     0, true  }
    };

    int failures = 0;
    const int num_cases = sizeof(cases) / sizeof(cases[0]);

    for (int i = 0; i < num_cases; ++i) {
        a.write(cases[i].a);
        b.write(cases[i].b);
        cin.write(cases[i].cin);
        sc_start(1, SC_NS);

        unsigned int got_sum = sum.read().to_uint();
        bool got_cout = cout_sig.read();
        bool ok = (got_sum == cases[i].exp_sum) && (got_cout == cases[i].exp_cout);

        std::cout << "Caso " << (i + 1) << ": "
                  << cases[i].a << " + " << cases[i].b
                  << " (cin=" << cases[i].cin << ") -> "
                  << "sum=" << got_sum << ", cout=" << got_cout
                  << " | " << (ok ? "PASS" : "FAIL") << std::endl;

        if (!ok) {
            ++failures;
        }
    }

    sc_close_vcd_trace_file(tf);
    return (failures == 0) ? 0 : 1;
}
