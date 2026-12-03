#include <fstream>
#include <iomanip>
#include <iostream>
#include <systemc.h>
#include "computer_pipeline.h"
#include "tools/assembler.h"

SC_MODULE(StopAtHalt) {
    sc_in<bool> clk;
    sc_in<bool> halted;

    void stop_when_halted() {
        wait(halted.posedge_event());
        wait(clk.negedge_event());
        wait(SC_ZERO_TIME);
        wait(SC_ZERO_TIME);
        wait(SC_ZERO_TIME);
        wait(SC_ZERO_TIME);
        wait(SC_ZERO_TIME);
        sc_stop();
    }

    SC_CTOR(StopAtHalt) {
        SC_THREAD(stop_when_halted);
    }
};

int sc_main(int, char*[]) {
    sc_clock clk("clk", 10, SC_NS, 0.5, 0, SC_NS, false);
    sc_signal<bool> rst("rst");
    ComputerPipeline cpu("cpu");
    StopAtHalt stop_at_halt("stop_at_halt");
    cpu.clk(clk);
    cpu.rst(rst);
    stop_at_halt.clk(clk);
    stop_at_halt.halted(cpu.halted);

    std::ifstream source("../programs/isa_demo.asm");
    if (!source) {
        std::cerr << "ERROR: no se pudo abrir ../programs/isa_demo.asm\n";
        return 1;
    }

    Assembler::ProgramImage program;
    try {
        program = Assembler::assemble(source);
    } catch (const std::exception& error) {
        std::cerr << "ERROR de ensamblado: " << error.what() << "\n";
        return 1;
    }

    if (program.entry_address != PC_RESET_ADDR.to_uint()) {
        std::cerr << "ERROR: el punto de entrada no coincide con el PC (0x"
                  << std::hex << PC_RESET_ADDR.to_uint() << ")\n";
        return 1;
    }

    for (const Assembler::Word& word : program.words) {
        cpu.instruction_ram.ram[word.address] = word.value;
    }

    sc_trace_file* trace = sc_create_vcd_trace_file("trace_isa");
    trace->set_time_unit(1, SC_NS);
    sc_trace(trace, clk, "clk");
    sc_trace(trace, rst, "rst");
    sc_trace(trace, cpu.pc_out, "PC");
    sc_trace(trace, cpu.if_inst, "IF_instruction");
    sc_trace(trace, cpu.if_id_inst, "ID_instruction");
    sc_trace(trace, cpu.id_ex_inst, "EX_instruction");
    sc_trace(trace, cpu.ex_mem_inst, "MEM_instruction");
    sc_trace(trace, cpu.mem_wb_inst, "WB_instruction");
    sc_trace(trace, cpu.alu_result, "ALU_result");
    sc_trace(trace, cpu.stall, "STALL");
    sc_trace(trace, cpu.branch_flush, "FLUSH");
    sc_trace(trace, cpu.halted, "HALTED");
    sc_trace(trace, cpu.mem_data_addr, "DMEM_address");
    sc_trace(trace, cpu.mem_data_wdata, "DMEM_write_data");
    sc_trace(trace, cpu.mem_read_data, "DMEM_read_data");
    sc_trace(trace, cpu.reg_bank.reg_q[0], "R0");
    sc_trace(trace, cpu.reg_bank.reg_q[1], "R1");
    sc_trace(trace, cpu.reg_bank.reg_q[2], "R2");
    sc_trace(trace, cpu.reg_bank.reg_q[3], "R3");
    sc_trace(trace, cpu.reg_bank.reg_q[4], "R4");
    sc_trace(trace, cpu.reg_bank.reg_q[5], "R5");
    sc_trace(trace, cpu.reg_bank.reg_q[6], "R6");
    sc_trace(trace, cpu.reg_bank.reg_q[7], "R7");

    rst.write(true);
    sc_start(10, SC_NS);
    rst.write(false);
    sc_start(10000, SC_NS);
    sc_close_vcd_trace_file(trace);

    if (!cpu.halted.read()) {
        std::cerr << "ERROR: el programa no llego a HLT\n";
        return 1;
    }

    std::cout << "DEMO ISA: R3=" << cpu.get_reg(3).to_uint()
              << ", DMEM[0x100]=0x" << std::hex << std::uppercase
              << std::setw(4) << std::setfill('0')
              << cpu.data_ram.ram[0x100].to_uint()
              << ", R7=0x" << std::setw(4) << cpu.get_reg(7).to_uint()
              << "\n";
    return 0;
}
