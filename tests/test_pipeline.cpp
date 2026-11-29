#include <iostream>
#include <systemc.h>
#include "computer_pipeline.h"

static bool saw_stall = false;
static bool saw_flush = false;
static bool saw_r1_42 = false;
static bool saw_if_prediction = false;
static bool saw_prediction_redirect = false;
static bool saw_r3_5 = false;

static void observe_cycle(ComputerPipeline& cpu) {
    if (cpu.stall.read()) saw_stall = true;
    if (cpu.branch_flush.read()) saw_flush = true;
    if (cpu.if_predicted_taken.read()) saw_if_prediction = true;
    if (cpu.if_predicted_taken.read() && cpu.if_is_branch.read() &&
        cpu.pc_next.read() == cpu.second_word.read().range(11, 0))
        saw_prediction_redirect = true;
    if (cpu.get_reg(1).to_uint() == 42u) saw_r1_42 = true;
    if (cpu.get_reg(3).to_uint() == 5u) saw_r3_5 = true;
    std::cout << std::dec;
}

int sc_main(int, char*[]) {
    sc_clock clk("clk", 10, SC_NS, 0.5, 0, SC_NS, false);
    sc_signal<bool> rst("rst");
    ComputerPipeline cpu("cpu");
    cpu.clk(clk); cpu.rst(rst);

    cpu.instruction_ram.ram[0x400] = asm_tipo_ldi(2);
    cpu.instruction_ram.ram[0x401] = 0x0100;
    cpu.instruction_ram.ram[0x402] = asm_tipo_ldi(3);
    cpu.instruction_ram.ram[0x403] = 5;
    cpu.instruction_ram.ram[0x404] = asm_tipo_mem(1, 2, FUNCT_LDA);
    cpu.instruction_ram.ram[0x405] = asm_tipo_alu(1, 3, FUNCT_ADD);
    cpu.instruction_ram.ram[0x406] = asm_tipo_s(FUNCT_NOP);
    cpu.instruction_ram.ram[0x407] = asm_tipo_j(FUNCT_JZ);
    cpu.instruction_ram.ram[0x408] = 0x40B;
    cpu.instruction_ram.ram[0x409] = asm_tipo_s(FUNCT_NOP);
    cpu.instruction_ram.ram[0x40A] = asm_tipo_s(FUNCT_NOP);
    cpu.instruction_ram.ram[0x40B] = asm_tipo_j(FUNCT_JMP);
    cpu.instruction_ram.ram[0x40C] = 0x407;
    cpu.instruction_ram.ram[0x40D] = asm_tipo_s(FUNCT_HLT);
    cpu.data_ram.ram[0x100] = 42;

    sc_trace_file* tf = sc_create_vcd_trace_file("trace_pipeline");
    tf->set_time_unit(1, SC_NS);
    sc_trace(tf, clk, "clk");
    sc_trace(tf, rst, "rst");
    sc_trace(tf, cpu.pc_out, "PC");
    sc_trace(tf, cpu.if_inst, "IF_inst");
    sc_trace(tf, cpu.if_id_inst, "IF_ID_inst");
    sc_trace(tf, cpu.id_ex_inst, "ID_EX_inst");
    sc_trace(tf, cpu.ex_mem_inst, "EX_MEM_inst");
    sc_trace(tf, cpu.mem_wb_inst, "MEM_WB_inst");
    sc_trace(tf, cpu.stall, "STALL");
    sc_trace(tf, cpu.branch_flush, "FLUSH");
    sc_trace(tf, cpu.forward_a, "FORWARD_A");
    sc_trace(tf, cpu.forward_b, "FORWARD_B");
    sc_trace(tf, cpu.alu_result, "ALU_result");
    sc_trace(tf, cpu.reg_rd1, "R_read1");
    sc_trace(tf, cpu.reg_rd2, "R_read2");
    sc_trace(tf, cpu.wb_wren, "WB_write");
    sc_trace(tf, cpu.wb_idx, "WB_index");
    sc_trace(tf, cpu.wb_d, "WB_data");
    sc_trace(tf, cpu.id_ex_mem_read, "ID_EX_mem_read");
    sc_trace(tf, cpu.id_ex_rd, "ID_EX_rd");
    sc_trace(tf, cpu.mem_read_data, "MEM_read_data");
    sc_trace(tf, cpu.reg_bank.reg_q[3], "R3");
    sc_trace(tf, cpu.branch_target, "Branch_target");
    sc_trace(tf, cpu.branch_valid, "Branch_valid");
    sc_trace(tf, cpu.branch_taken, "Branch_taken");
    sc_trace(tf, cpu.if_predicted_taken, "IF_predicted_taken");
    sc_trace(tf, cpu.if_pc, "IF_PC");
    sc_trace(tf, cpu.pc_next, "PC_next");

    rst.write(true);
    sc_start(10, SC_NS);
    rst.write(false);

    observe_cycle(cpu);
    sc_start(10, SC_NS); observe_cycle(cpu);
    sc_start(10, SC_NS); observe_cycle(cpu);
    sc_start(10, SC_NS); observe_cycle(cpu);
    sc_start(10, SC_NS); observe_cycle(cpu);
    sc_start(10, SC_NS); observe_cycle(cpu);
    sc_start(10, SC_NS); observe_cycle(cpu);
    sc_start(10, SC_NS); observe_cycle(cpu);
    sc_start(10, SC_NS); observe_cycle(cpu);
    sc_start(10, SC_NS); observe_cycle(cpu);
    sc_start(10, SC_NS); observe_cycle(cpu);
    sc_start(10, SC_NS); observe_cycle(cpu);
    sc_start(10, SC_NS); observe_cycle(cpu);
    sc_start(10, SC_NS); observe_cycle(cpu);
    sc_start(10, SC_NS); observe_cycle(cpu);
    sc_start(10, SC_NS); observe_cycle(cpu);
    sc_start(10, SC_NS); observe_cycle(cpu);
    sc_start(10, SC_NS); observe_cycle(cpu);

    sc_close_vcd_trace_file(tf);
    bool r1_ok = saw_r1_42;
    std::cout << "\nVALIDACION: LDA→ADD stall=" << saw_stall
              << ", R1=42=" << r1_ok << ", LDI R3=5=" << saw_r3_5
              << ", branch flush=" << saw_flush
              << ", IF learned prediction=" << saw_if_prediction
              << ", predicted PC redirect=" << saw_prediction_redirect << "\n";
    return (r1_ok && saw_r3_5 && saw_stall && saw_flush &&
            saw_if_prediction && saw_prediction_redirect) ? 0 : 1;
}
