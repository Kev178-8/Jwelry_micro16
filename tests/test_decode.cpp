#include <iomanip>
#include <iostream>
#include <systemc.h>
#include "decoder.h"
#include "pc.h"

static void clk_cycle(int n = 1) { sc_start(10 * n, SC_NS); }

static void check(const char* label, bool ok, int& failures) {
    std::cout << (ok ? "PASS" : "FAIL") << " - " << label << "\n";
    if (!ok) ++failures;
}

int sc_main(int, char*[]) {
    sc_clock clk("clk", 10, SC_NS, 0.5, 0, SC_NS, true);

    sc_signal<inst_t> dec_inst("dec_inst");
    sc_signal<opcode_t> dec_opcode("dec_opcode");
    sc_signal<reg_idx_t> dec_rd("dec_rd");
    sc_signal<reg_idx_t> dec_rs("dec_rs");
    sc_signal<sc_uint<6>> dec_funct("dec_funct");

    Decoder dec("decoder");
    dec.inst(dec_inst);
    dec.opcode(dec_opcode);
    dec.rd(dec_rd);
    dec.rs(dec_rs);
    dec.funct(dec_funct);

    sc_signal<bool> pc_rst("pc_rst");
    sc_signal<bool> pc_en("pc_en");
    sc_signal<bool> pc_load("pc_load");
    sc_signal<addr_t> pc_next("pc_next");
    sc_signal<addr_t> pc_out("pc_out");

    PC pc("pc");
    pc.clk(clk);
    pc.rst(pc_rst);
    pc.en(pc_en);
    pc.load(pc_load);
    pc.next_addr(pc_next);
    pc.pc_out(pc_out);

    sc_trace_file* tf = sc_create_vcd_trace_file("test_decode");
    tf->set_time_unit(1, SC_NS);
    sc_trace(tf, dec_inst, "dec_inst");
    sc_trace(tf, dec_opcode, "dec_opcode");
    sc_trace(tf, dec_rd, "dec_rd");
    sc_trace(tf, dec_rs, "dec_rs");
    sc_trace(tf, dec_funct, "dec_funct");
    sc_trace(tf, pc_out, "pc_out");

    int failures = 0;
    pc_rst.write(false);
    pc_en.write(false);
    pc_load.write(false);
    pc_next.write(0);

    dec_inst.write(0x3040);
    sc_start(1, SC_NS);
    check("opcode=3 (TIPO_R_ALU)", dec_opcode.read() == 3u, failures);
    check("rd=0", dec_rd.read() == 0u, failures);
    check("rs=1", dec_rs.read() == 1u, failures);
    check("funct=0 (FUNCT_ADD)", dec_funct.read() == 0u, failures);

    check("PC inicial = 0x400",
          pc_out.read() == sc_uint<12>(0x400), failures);

    pc_rst.write(true);
    clk_cycle(1);
    check("PC tras rst=1 -> 0x400",
          pc_out.read() == sc_uint<12>(0x400), failures);

    pc_rst.write(false);
    pc_en.write(true);
    clk_cycle(1);
    check("PC tras en=1 -> 0x401",
          pc_out.read() == sc_uint<12>(0x401), failures);

    pc_en.write(false);
    clk_cycle(1);
    check("PC con en=0 mantiene 0x401",
          pc_out.read() == sc_uint<12>(0x401), failures);

    pc_load.write(true);
    pc_next.write(0x800);
    clk_cycle(1);
    check("PC tras load=1 -> 0x800",
          pc_out.read() == sc_uint<12>(0x800), failures);

    sc_close_vcd_trace_file(tf);
    return (failures == 0) ? 0 : 1;
}
