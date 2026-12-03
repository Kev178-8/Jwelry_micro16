#include <iostream>
#include <sstream>
#include <systemc.h>
#include "computer_pipeline.h"
#include "tools/assembler.h"

int sc_main(int, char*[]) {
    sc_clock clk("clk", 10, SC_NS, 0.5, 0, SC_NS, false);
    sc_signal<bool> rst("rst");
    ComputerPipeline cpu("cpu");
    cpu.clk(clk);
    cpu.rst(rst);

    cpu.instruction_ram.ram[0x400] = asm_tipo_ldi(2);
    cpu.instruction_ram.ram[0x401] = 0x0100;
    cpu.instruction_ram.ram[0x402] = asm_tipo_ldi(3);
    cpu.instruction_ram.ram[0x403] = 5;
    cpu.instruction_ram.ram[0x404] = asm_tipo_mem(2, 3, FUNCT_STA);
    cpu.instruction_ram.ram[0x405] = asm_tipo_mem(1, 2, FUNCT_LDA);
    cpu.instruction_ram.ram[0x406] = asm_tipo_alu(1, 3, FUNCT_ADD);
    cpu.instruction_ram.ram[0x407] = asm_tipo_alu(1, 1, FUNCT_CMP);
    cpu.instruction_ram.ram[0x408] = asm_tipo_j(FUNCT_JZ);
    cpu.instruction_ram.ram[0x409] = 0x40C;
    cpu.instruction_ram.ram[0x40A] = asm_tipo_ldi(0);
    cpu.instruction_ram.ram[0x40B] = 0xBEEF;
    cpu.instruction_ram.ram[0x40C] = asm_tipo_alu(2, 3, FUNCT_CMP);
    cpu.instruction_ram.ram[0x40D] = asm_tipo_j(FUNCT_JNC);
    cpu.instruction_ram.ram[0x40E] = 0x411;
    cpu.instruction_ram.ram[0x40F] = asm_tipo_ldi(0);
    cpu.instruction_ram.ram[0x410] = 0xCAFE;
    cpu.instruction_ram.ram[0x411] = asm_tipo_ldi(6);
    cpu.instruction_ram.ram[0x412] = 6;
    cpu.instruction_ram.ram[0x413] = asm_tipo_ldi(7);
    cpu.instruction_ram.ram[0x414] = 7;
    cpu.instruction_ram.ram[0x415] = asm_tipo_alu(6, 7, FUNCT_MUL);
    cpu.instruction_ram.ram[0x416] = asm_tipo_s(FUNCT_HLT);
    cpu.instruction_ram.ram[0x417] = asm_tipo_ldi(5);
    cpu.instruction_ram.ram[0x418] = 0x5555;

    sc_trace_file* tf = sc_create_vcd_trace_file("trace_pipeline_features");
    tf->set_time_unit(1, SC_NS);
    sc_trace(tf, clk, "clk");
    sc_trace(tf, rst, "rst");
    sc_trace(tf, cpu.pc_out, "PC");
    sc_trace(tf, cpu.id_ex_inst, "EX_instruction");
    sc_trace(tf, cpu.alu_result, "ALU_result");
    sc_trace(tf, cpu.flag_zero, "FLAG_Z");
    sc_trace(tf, cpu.flag_carry, "FLAG_C");
    sc_trace(tf, cpu.flag_negative, "FLAG_N");
    sc_trace(tf, cpu.branch_taken, "BRANCH_taken");
    sc_trace(tf, cpu.branch_flush, "BRANCH_flush");
    sc_trace(tf, cpu.halted, "HALTED");
    sc_trace(tf, cpu.reg_bank.reg_q[0], "R0");
    sc_trace(tf, cpu.reg_bank.reg_q[1], "R1");
    sc_trace(tf, cpu.reg_bank.reg_q[2], "R2");
    sc_trace(tf, cpu.reg_bank.reg_q[3], "R3");
    sc_trace(tf, cpu.reg_bank.reg_q[6], "R6");
    sc_trace(tf, cpu.reg_bank.reg_q[7], "R7");
    sc_trace(tf, cpu.reg_bank.reg_q[5], "R5");
    sc_trace(tf, cpu.ex_mem_addr, "MEM_addr");
    sc_trace(tf, cpu.ex_mem_store, "MEM_write_data");
    sc_trace(tf, cpu.ex_mem_mem_write, "MEM_write");
    sc_trace(tf, cpu.ex_mem_mem_read, "MEM_read");
    sc_trace(tf, cpu.mem_read_data, "MEM_read_data");
    sc_trace(tf, cpu.forward_a, "FORWARD_A");
    sc_trace(tf, cpu.forward_b, "FORWARD_B");
    sc_trace(tf, cpu.wb_wren, "WB_enable");
    sc_trace(tf, cpu.wb_idx, "WB_index");
    sc_trace(tf, cpu.wb_d, "WB_data");
    sc_trace(tf, cpu.ex_a, "EX_a");
    sc_trace(tf, cpu.ex_b, "EX_b");
    sc_trace(tf, cpu.id_ex_pc, "EX_PC");
    sc_trace(tf, cpu.halt_request, "HALT_request");

    rst.write(true);
    sc_start(10, SC_NS);
    rst.write(false);
    sc_start(300, SC_NS);

    bool store_ok = cpu.data_ram.ram[0x100] == 5u;
    bool load_add_ok = cpu.get_reg(1) == 10u;
    bool jz_ok = cpu.get_reg(0) == 0u;
    bool jnc_ok = cpu.get_reg(0) == 0u;
    bool flags_ok = !cpu.flag_zero.read() && !cpu.flag_carry.read() &&
                    !cpu.flag_negative.read();
    bool halt_ok = cpu.halted.read() && cpu.get_reg(5) == 0u &&
                   cpu.pc_out.read() == 0x417u;
    bool mul_pipeline_ok = cpu.get_reg(6) == 42u;

    std::istringstream mul_source("MUL R6, R7\n");
    const Assembler::ProgramImage mul_program = Assembler::assemble(mul_source);
    const bool mul_assembly_ok =
        mul_program.words.size() == 1 &&
        mul_program.words[0].value == asm_tipo_alu(6, 7, FUNCT_MUL).to_uint();

    std::cout << "STA MEM[0x100]=5: " << (store_ok ? "PASS" : "FAIL") << "\n"
              << "LDA + ADD gives R1=10: " << (load_add_ok ? "PASS" : "FAIL") << "\n"
              << "CMP + JZ skips wrong path: " << (jz_ok ? "PASS" : "FAIL") << "\n"
              << "CMP + JNC skips wrong path: " << (jnc_ok ? "PASS" : "FAIL") << "\n"
              << "MUL R6=6*7 gives 42: " << (mul_pipeline_ok ? "PASS" : "FAIL") << "\n"
              << "Assembler accepts MUL R6, R7: "
              << (mul_assembly_ok ? "PASS" : "FAIL") << "\n"
              << "Final flags Z=0,C=0,N=0: " << (flags_ok ? "PASS" : "FAIL") << "\n"
              << "HLT freezes before R5 write: " << (halt_ok ? "PASS" : "FAIL") << "\n";

    sc_close_vcd_trace_file(tf);
    return (store_ok && load_add_ok && jz_ok && jnc_ok && mul_pipeline_ok &&
            mul_assembly_ok && flags_ok && halt_ok) ? 0 : 1;
}
