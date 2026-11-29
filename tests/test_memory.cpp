#include <iomanip>
#include <iostream>
#include <systemc.h>
#include "register_bank.h"
#include "ram.h"

// Avanza N ciclos completos de reloj (posedge a posedge)
// con clk de periodo 10 ns, start_high=true (posedge cada 10 ns)
static void clk_cycle(int n = 1) { sc_start(10 * n, SC_NS); }

int sc_main(int argc, char* argv[]) {
    (void)argc; (void)argv;

    // Reloj 10 ns, arranca en alto, primer posedge a t=10 ns
    sc_clock clk("clk", 10, SC_NS, 0.5, 0, SC_NS, true);
    sc_signal<bool> rst("rst");

    // ---- Banco de registros ----
    sc_signal<bool>        wr_en("wr_en");
    sc_signal<sc_uint<3>>  rd_idx1("rd_idx1");
    sc_signal<sc_uint<3>>  rd_idx2("rd_idx2");
    sc_signal<sc_uint<3>>  wr_idx("wr_idx");
    sc_signal<sc_uint<16>> wr_data("wr_data");
    sc_signal<sc_uint<16>> rd_data1("rd_data1");
    sc_signal<sc_uint<16>> rd_data2("rd_data2");

    RegisterBank regbank("register_bank");
    regbank.clk(clk); regbank.rst(rst); regbank.wr_en(wr_en);
    regbank.rd_idx1(rd_idx1); regbank.rd_idx2(rd_idx2);
    regbank.wr_idx(wr_idx); regbank.wr_data(wr_data);
    regbank.rd_data1(rd_data1); regbank.rd_data2(rd_data2);

    // ---- RAM ----
    sc_signal<bool>        mem_read("mem_read");
    sc_signal<bool>        mem_write("mem_write");
    sc_signal<sc_uint<12>> addr("addr");
    sc_signal<sc_uint<16>> wdata("wdata");
    sc_signal<sc_uint<16>> rdata("rdata");

    RAM ram("ram");
    ram.clk(clk); ram.rst(rst); ram.mem_read(mem_read);
    ram.mem_write(mem_write); ram.addr(addr);
    ram.wdata(wdata); ram.rdata(rdata);

    // ---- Traza VCD ----
    sc_trace_file* tf = sc_create_vcd_trace_file("test_memory");
    tf->set_time_unit(1, SC_NS);
    sc_trace(tf, clk,       "clk");
    sc_trace(tf, rst,       "rst");
    sc_trace(tf, wr_en,     "wr_en");
    sc_trace(tf, wr_idx,    "wr_idx");
    sc_trace(tf, wr_data,   "wr_data");
    sc_trace(tf, rd_idx1,   "rd_idx1");
    sc_trace(tf, rd_data1,  "rd_data1");
    sc_trace(tf, mem_read,  "mem_read");
    sc_trace(tf, mem_write, "mem_write");
    sc_trace(tf, addr,      "addr");
    sc_trace(tf, wdata,     "wdata");
    sc_trace(tf, rdata,     "rdata");

    int failures = 0;

    // ---- Reset (1 ciclo con rst=1) ----
    rst.write(true);
    wr_en.write(false); wr_idx.write(0); wr_data.write(0);
    rd_idx1.write(0); rd_idx2.write(0);
    mem_read.write(false); mem_write.write(false);
    addr.write(0); wdata.write(0);
    clk_cycle(1);         // posedge en t=10 → todos los registros = 0
    rst.write(false);
    clk_cycle(1);         // posedge en t=20 → módulos ven rst=0

    // ---- Prueba 1: Escribir 0xAAAA en R3, leer R3 ----
    wr_en.write(true);
    wr_idx.write(3);
    wr_data.write(0xAAAA);
    rd_idx1.write(3);
    clk_cycle(1);         // posedge en t=30 → R3 ← 0xAAAA (escribe)
    wr_en.write(false);   // desactiva escritura
    clk_cycle(1);         // posedge en t=40 → lectura estabilizada

    unsigned int r3 = rd_data1.read().to_uint();
    bool ok1 = (r3 == 0xAAAAu);
    std::cout << "Prueba 1 (R3 = 0xAAAA):             leido=0x"
              << std::hex << std::uppercase << std::setw(4) << std::setfill('0')
              << r3 << std::dec << " | " << (ok1 ? "PASS" : "FAIL") << "\n";
    if (!ok1) ++failures;

    // ---- Prueba 2: wr_en=0, intento de escribir 0x5555 en R3 ----
    wr_en.write(false);
    wr_data.write(0x5555);
    clk_cycle(1);         // posedge en t=50 → R3 debe mantener 0xAAAA
    wr_data.write(0);
    clk_cycle(1);         // lectura estabilizada

    r3 = rd_data1.read().to_uint();
    bool ok2 = (r3 == 0xAAAAu);
    std::cout << "Prueba 2 (wr_en=0 mantiene R3):     leido=0x"
              << std::hex << std::uppercase << std::setw(4) << std::setfill('0')
              << r3 << std::dec << " | " << (ok2 ? "PASS" : "FAIL") << "\n";
    if (!ok2) ++failures;

    wr_en.write(false); wr_data.write(0);
    // ---- Prueba 3: Escribir 0x1234 en RAM[0x100], luego leer ----
    mem_write.write(true);
    mem_read.write(false);
    addr.write(0x100);
    wdata.write(0x1234);
    clk_cycle(1);         // posedge en t=50 → RAM[0x100] ← 0x1234

    mem_write.write(false);
    mem_read.write(true);
    clk_cycle(1);         // posedge en t=60 → rdata ← RAM[0x100]

    unsigned int rv = rdata.read().to_uint();
    bool ok3 = (rv == 0x1234u);
    std::cout << "Prueba 3 (RAM[0x100] = 0x1234):     leido=0x"
              << std::hex << std::uppercase << std::setw(4) << std::setfill('0')
              << rv << std::dec << " | " << (ok3 ? "PASS" : "FAIL") << "\n";
    if (!ok3) ++failures;

    mem_read.write(false);

    // ---- Prueba 4: rst=1 → R0-R7 vuelven a 0 ----
    rst.write(true);
    clk_cycle(1);         // posedge en t=70 → reset
    rst.write(false);
    clk_cycle(1);         // estabilización

    bool ok4 = true;
    for (unsigned int i = 0; i < NUM_REGS; ++i) {
        rd_idx1.write(i);
        sc_start(1, SC_NS);   // delta asíncrono
        if (rd_data1.read().to_uint() != 0u) ok4 = false;
    }
    rd_idx1.write(3);
    sc_start(1, SC_NS);
    std::cout << "Prueba 4 (rst=1 → R0-R7=0):         R3=0x"
              << std::hex << std::uppercase << std::setw(4) << std::setfill('0')
              << rd_data1.read().to_uint() << std::dec
              << " | " << (ok4 ? "PASS" : "FAIL") << "\n";
    if (!ok4) ++failures;

    sc_close_vcd_trace_file(tf);
    return (failures == 0) ? 0 : 1;
}
