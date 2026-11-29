#pragma once
#include <systemc.h>
#include "config.h"
#include "isa.h"
#include "pc.h"
#include "ram.h"
#include "instruction_memory.h"
#include "decoder.h"
#include "register_bank.h"
#include "alu.h"
#include "pipeline_regs.h"
#include "forwarding_unit.h"
#include "hazard_unit.h"
#include "branch_predictor.h"
#include "flag_register.h"
#include "halt_unit.h"
#include "pipeline_trace.h"

SC_MODULE(ComputerPipeline) {
    sc_in<bool> clk;
    sc_in<bool> rst;

    PC pc;
    InstructionMemory instruction_ram;
    RAM data_ram;
    Decoder decoder;
    RegisterBank reg_bank;
    ALU alu;
    IF_ID if_id;
    ID_EX id_ex;
    EX_MEM ex_mem;
    MEM_WB mem_wb;
    ForwardingUnit forwarding;
    HazardUnit hazard;
    BranchPredictor predictor;
    FlagRegister flags;
    HaltUnit halt_unit;
    PipelineConsoleTrace console_trace;

    sc_signal<addr_t> pc_out;
    sc_signal<addr_t> pc_next;
    sc_signal<bool> pc_en, pc_load;

    sc_signal<addr_t> if_id_pc, id_ex_pc, ex_mem_pc;
    sc_signal<inst_t> if_inst, if_id_inst, id_ex_inst, ex_mem_inst, mem_wb_inst;
    sc_signal<data_t> if_id_second;
    sc_signal<bool> if_id_valid, id_ex_valid, ex_mem_valid, mem_wb_valid;

    sc_signal<opcode_t> id_opcode;
    sc_signal<reg_idx_t> id_rd, id_rs, id_ex_rd, id_ex_rs, ex_mem_rd, mem_wb_rd;
    sc_signal<sc_uint<6>> id_funct, id_ex_funct;
    sc_signal<data_t> id_reg_a, id_reg_b, id_immediate;
    sc_signal<data_t> id_ex_reg_a, id_ex_reg_b, id_ex_immediate;
    sc_signal<bool> id_reg_write, id_mem_read, id_mem_write, id_is_branch;
    sc_signal<sc_uint<2>> id_wb_src, id_ex_wb_src, ex_mem_wb_src;
    sc_signal<sc_uint<4>> id_alu_op, id_ex_alu_op;

    sc_signal<bool> id_ex_reg_write, id_ex_mem_read, id_ex_mem_write, id_ex_is_branch;
    sc_signal<bool> ex_mem_reg_write, ex_mem_mem_read, ex_mem_mem_write;
    sc_signal<sc_uint<2>> forward_a, forward_b;
    sc_signal<data_t> ex_a, ex_b, alu_result, alu_zero_value;
    sc_signal<data_t> ex_store_data, ex_mem_result, ex_mem_store;
    sc_signal<addr_t> ex_mem_addr;
    sc_signal<data_t> ex_mem_immediate, mem_wb_wb_data;
    sc_signal<bool> alu_zero, alu_negative, alu_carry;
    sc_signal<bool> flag_zero, flag_negative, flag_carry, flag_enable;
    sc_signal<data_t> mem_read_data;
    sc_signal<bool> mem_data_read, mem_data_write;
    sc_signal<addr_t> mem_data_addr;
    sc_signal<data_t> mem_data_wdata;
    sc_signal<bool> stall, branch_flush;
    sc_signal<bool> id_ex_flush;
    sc_signal<bool> halt_request, halted, if_id_flush;
    sc_signal<bool> branch_valid, branch_taken, predicted_taken;
    sc_signal<bool> if_is_branch, if_predicted_taken, id_if_predicted, id_ex_predicted;
    sc_signal<addr_t> branch_pc, branch_target;
    sc_signal<bool> mem_wb_reg_write;
    sc_signal<bool> mem_wb_flush, inst_mem_write;
    sc_signal<data_t> inst_wdata;
    sc_signal<sc_uint<2>> mem_wb_wb_src;
    sc_signal<data_t> wb_data;
    sc_signal<sc_uint<16>> reg_rd1, reg_rd2;
    sc_signal<bool> wb_wren;
    sc_signal<sc_uint<3>> wb_idx;
    sc_signal<data_t> wb_d;
    sc_signal<inst_t> second_word;
    sc_signal<addr_t> ex_calculated_addr;

    sc_signal<addr_t> inst_addr;
    sc_signal<bool> inst_read;
    sc_signal<data_t> inst_rdata;
    sc_signal<addr_t> inst_addr2;
    sc_signal<bool> inst_read2;
    sc_signal<data_t> inst_rdata2;
    sc_signal<addr_t> if_pc;

    void latch_fetch_pc() {
        if (rst.read()) {
            if_pc.write(PC_RESET_ADDR);
        } else {
            if_pc.write(pc_out.read());
        }
    }

    void drive_instruction_fetch() {
        inst_addr.write(if_pc.read());
        inst_addr2.write((if_pc.read().to_uint() + 1u) & 0xFFFu);
        inst_read.write(true);
        inst_read2.write(true);
    }

    void fetch_instruction() {
        if_inst.write(inst_rdata.read());
    }

    void decode_if_instruction() {
        if_is_branch.write(get_opcode(if_inst.read()) == TIPO_J);
    }

    void get_second_word() {
        second_word.write(inst_rdata2.read());
    }

    void fetch_control() {
        sc_uint<4> op = get_opcode(if_inst.read());
        bool two_words = (op == TIPO_LDI || op == TIPO_J);
        bool redirect = branch_flush.read();
        bool predicted_branch = if_is_branch.read() && if_predicted_taken.read();

        if (halted.read()) {
            pc_load.write(false);
            pc_en.write(false);
        } else if (halt_request.read()) {
            pc_load.write(true);
            pc_en.write(false);
            pc_next.write((id_ex_pc.read().to_uint() + 1u) & 0xFFFu);
        } else if (redirect) {
            pc_load.write(true);
            pc_en.write(false);
            pc_next.write(branch_taken.read()
                              ? branch_target.read()
                              : addr_t((id_ex_pc.read().to_uint() + 2u) & 0xFFFu));
        } else if (stall.read()) {
            pc_load.write(false);
            pc_en.write(false);
        } else if (predicted_branch) {
            pc_load.write(true);
            pc_en.write(false);
            pc_next.write(second_word.read().range(11, 0));
        } else if (two_words) {
            pc_load.write(true);
            pc_en.write(false);
            pc_next.write((if_pc.read().to_uint() + 2u) & 0xFFFu);
        } else {
            pc_load.write(false);
            pc_en.write(true);
        }
    }

    void decode_control() {
        inst_t inst = if_id_inst.read();
        opcode_t op = get_opcode(inst);
        sc_uint<6> fn = get_funct(inst);

        bool rw = false, mr = false, mw = false, branch = false;
        sc_uint<2> wb = 0;
        sc_uint<4> aluop = 0;

        if (op == TIPO_S) {
            aluop = 0;
        } else if (op == TIPO_LDI) {
            rw = true; wb = 2;
        } else if (op == TIPO_R_MEM) {
            if (fn == FUNCT_LDA) { rw = true; mr = true; wb = 1; }
            else if (fn == FUNCT_STA) { mw = true; }
            else { rw = true; wb = 0; aluop = 0; }
        } else if (op == TIPO_R_ALU) {
            rw = (fn != FUNCT_CMP);
            wb = 0;
            aluop = (fn == FUNCT_CMP) ? 1u : fn.range(3, 0);
        } else if (op == TIPO_J) {
            branch = true;
        }

        id_reg_write.write(rw); id_mem_read.write(mr); id_mem_write.write(mw);
        id_wb_src.write(wb); id_alu_op.write(aluop); id_is_branch.write(branch);
        id_immediate.write(if_id_second.read());
    }

    void execute_muxes() {
        data_t a = id_ex_reg_a.read();
        data_t b = id_ex_reg_b.read();
        sc_uint<2> fa = forward_a.read();
        sc_uint<2> fb = forward_b.read();

        if (fa == 1) {
            a = mem_wb_wb_data.read();
        } else if (fa == 2) {
            if (ex_mem_wb_src.read() == 1) a = mem_read_data.read();
            else if (ex_mem_wb_src.read() == 2) a = ex_mem_immediate.read();
            else a = ex_mem_result.read();
        }
        if (fb == 1) {
            b = mem_wb_wb_data.read();
        } else if (fb == 2) {
            if (ex_mem_wb_src.read() == 1) b = mem_read_data.read();
            else if (ex_mem_wb_src.read() == 2) b = ex_mem_immediate.read();
            else b = ex_mem_result.read();
        }

        if (id_ex_inst.read().range(15, 12) == TIPO_R_MEM &&
            id_ex_funct.read() == FUNCT_MOV) {
            ex_a.write(0); ex_b.write(b);
        } else {
            ex_a.write(a); ex_b.write(b);
        }
    }

    void execute_branch_and_mem() {
        inst_t inst = id_ex_inst.read();
        sc_uint<4> op = get_opcode(inst);
        sc_uint<6> fn = id_ex_funct.read();

        bool bvalid = id_ex_valid.read() && (op == TIPO_J);
        bool btaken = false;
        if (fn == FUNCT_JMP) btaken = true;
        else if (fn == FUNCT_JZ) btaken = flag_zero.read();
        else if (fn == FUNCT_JNC) btaken = !flag_carry.read();

        branch_valid.write(bvalid);
        branch_taken.write(btaken);
        branch_pc.write(id_ex_pc.read());
        branch_target.write(id_ex_immediate.read().range(11, 0));

        bool is_store = (op == TIPO_R_MEM && fn == FUNCT_STA);
        addr_t memaddr = (is_store ? ex_a.read() : ex_b.read()).range(11, 0);
        ex_calculated_addr.write(memaddr);
        ex_store_data.write(ex_b.read());
    }

    void drive_id_ex_flush() {
        id_ex_flush.write(stall.read() || branch_flush.read() || halt_request.read());
        if_id_flush.write(branch_flush.read() || halt_request.read());
    }

    void drive_flag_enable() {
        flag_enable.write(id_ex_valid.read() &&
                          get_opcode(id_ex_inst.read()) == TIPO_R_ALU);
    }

    void drive_data_ram() {
        mem_data_read.write(ex_mem_mem_read.read());
        mem_data_write.write(ex_mem_mem_write.read());
        mem_data_addr.write(ex_mem_addr.read());
        mem_data_wdata.write(ex_mem_store.read());
    }

    void writeback_mux() {
        sc_uint<2> src = ex_mem_wb_src.read();
        data_t d = ex_mem_result.read();
        if (src == 1) d = mem_read_data.read();
        else if (src == 2) d = ex_mem_immediate.read();

        wb_data.write(d);
        wb_wren.write(mem_wb_reg_write.read());
        wb_idx.write(mem_wb_rd.read());
        wb_d.write(mem_wb_wb_data.read());
    }

    SC_CTOR(ComputerPipeline)
        : pc("pc"), instruction_ram("instruction_ram"), data_ram("data_ram"),
          decoder("decoder"), reg_bank("reg_bank"), alu("alu"),
          if_id("if_id"), id_ex("id_ex"), ex_mem("ex_mem"), mem_wb("mem_wb"),
        forwarding("forwarding"), hazard("hazard"), predictor("predictor"),
        flags("flags"), halt_unit("halt_unit"), console_trace("console_trace")
    {
        inst_mem_write.write(false);
        inst_wdata.write(0);
        mem_wb_flush.write(false);
        if_pc.write(PC_RESET_ADDR);

        pc.clk(clk); pc.rst(rst); pc.en(pc_en); pc.load(pc_load); pc.next_addr(pc_next); pc.pc_out(pc_out);

        instruction_ram.clk(clk); instruction_ram.rst(rst);
        instruction_ram.read_a(inst_read); instruction_ram.read_b(inst_read2);
        instruction_ram.write_en(inst_mem_write); instruction_ram.addr_a(inst_addr);
        instruction_ram.addr_b(inst_addr2); instruction_ram.write_data(inst_wdata);
        instruction_ram.data_a(inst_rdata); instruction_ram.data_b(inst_rdata2);

        data_ram.clk(clk); data_ram.rst(rst); data_ram.mem_read(mem_data_read);
        data_ram.mem_write(mem_data_write); data_ram.addr(mem_data_addr);
        data_ram.wdata(mem_data_wdata); data_ram.rdata(mem_read_data);

        decoder.inst(if_id_inst); decoder.opcode(id_opcode); decoder.rd(id_rd);
        decoder.rs(id_rs); decoder.funct(id_funct);

        reg_bank.clk(clk); reg_bank.rst(rst); reg_bank.wr_en(wb_wren);
        reg_bank.rd_idx1(id_rd); reg_bank.rd_idx2(id_rs);
        reg_bank.wr_idx(wb_idx); reg_bank.wr_data(wb_d);
        reg_bank.rd_data1(reg_rd1); reg_bank.rd_data2(reg_rd2);

        alu.a(ex_a); alu.b(ex_b); alu.alu_op(id_ex_alu_op);
        alu.result(alu_result); alu.zero(alu_zero); alu.negative(alu_negative); alu.carry(alu_carry);

        flags.clk(clk); flags.rst(rst); flags.enable(flag_enable);
        flags.zero_in(alu_zero); flags.carry_in(alu_carry); flags.negative_in(alu_negative);
        flags.zero(flag_zero); flags.carry(flag_carry); flags.negative(flag_negative);

        halt_unit.clk(clk); halt_unit.rst(rst); halt_unit.valid(id_ex_valid);
        halt_unit.instruction(id_ex_inst); halt_unit.halt_request(halt_request);
        halt_unit.halted(halted);

        console_trace.clk(clk); console_trace.rst(rst); console_trace.stall(stall);
        console_trace.flush(branch_flush); console_trace.halted(halted);
        console_trace.pc(pc_out); console_trace.fetch_inst(if_inst);
        console_trace.id_inst(if_id_inst); console_trace.ex_inst(id_ex_inst);
        console_trace.mem_inst(ex_mem_inst); console_trace.wb_inst(mem_wb_inst);
        console_trace.id_valid(if_id_valid); console_trace.ex_valid(id_ex_valid);
        console_trace.mem_valid(ex_mem_valid); console_trace.wb_valid(mem_wb_valid);
        console_trace.reg0(reg_bank.reg_q[0]); console_trace.reg1(reg_bank.reg_q[1]);
        console_trace.reg2(reg_bank.reg_q[2]);

        if_id.clk(clk); if_id.rst(rst); if_id.stall(stall); if_id.flush(if_id_flush);
        if_id.pc_in(if_pc); if_id.inst_in(if_inst); if_id.second_in(second_word);
        if_id.predicted_in(if_predicted_taken);
        if_id.pc_out(if_id_pc); if_id.inst_out(if_id_inst); if_id.valid_out(if_id_valid);
        if_id.second_out(if_id_second);
        if_id.predicted_out(id_if_predicted);

        id_ex.clk(clk); id_ex.rst(rst); id_ex.flush(id_ex_flush);
        id_ex.pc_in(if_id_pc); id_ex.inst_in(if_id_inst);
        id_ex.rd_in(id_rd); id_ex.rs_in(id_rs); id_ex.funct_in(id_funct);
        id_ex.reg_a_in(reg_rd1); id_ex.reg_b_in(reg_rd2); id_ex.immediate_in(id_immediate);
        id_ex.reg_write_in(id_reg_write); id_ex.mem_read_in(id_mem_read);
        id_ex.mem_write_in(id_mem_write); id_ex.valid_in(if_id_valid);
        id_ex.wb_src_in(id_wb_src); id_ex.alu_op_in(id_alu_op);
        id_ex.is_branch_in(id_is_branch); id_ex.predicted_in(id_if_predicted);
        id_ex.pc_out(id_ex_pc); id_ex.inst_out(id_ex_inst); id_ex.rd_out(id_ex_rd);
        id_ex.rs_out(id_ex_rs); id_ex.funct_out(id_ex_funct);
        id_ex.reg_a_out(id_ex_reg_a); id_ex.reg_b_out(id_ex_reg_b);
        id_ex.immediate_out(id_ex_immediate); id_ex.reg_write_out(id_ex_reg_write);
        id_ex.mem_read_out(id_ex_mem_read); id_ex.mem_write_out(id_ex_mem_write);
        id_ex.valid_out(id_ex_valid); id_ex.wb_src_out(id_ex_wb_src);
        id_ex.alu_op_out(id_ex_alu_op); id_ex.is_branch_out(id_ex_is_branch);
        id_ex.predicted_out(id_ex_predicted);

        forwarding.id_ex_rs(id_ex_rs); forwarding.id_ex_rd(id_ex_rd);
        forwarding.ex_mem_rd(ex_mem_rd); forwarding.mem_wb_rd(mem_wb_rd);
        forwarding.ex_mem_we(ex_mem_reg_write); forwarding.mem_wb_we(mem_wb_reg_write);
        forwarding.ex_mem_mem_read(ex_mem_mem_read);
        forwarding.forward_a(forward_a); forwarding.forward_b(forward_b);

        hazard.ex_mem_read(id_ex_mem_read); hazard.ex_rd(id_ex_rd);
        hazard.id_opcode(id_opcode); hazard.id_rd(id_rd); hazard.id_rs(id_rs); hazard.stall(stall);

        predictor.clk(clk); predictor.rst(rst);
        predictor.fetch_pc(if_pc);
        predictor.fetch_is_branch(if_is_branch);
        predictor.resolved_valid(branch_valid); predictor.resolved_taken(branch_taken);
        predictor.resolved_pc(branch_pc); predictor.resolved_predicted(id_ex_predicted);
        predictor.fetch_predicted(if_predicted_taken); predictor.flush(branch_flush);

        ex_mem.clk(clk); ex_mem.rst(rst); ex_mem.flush(branch_flush);
        ex_mem.inst_in(id_ex_inst); ex_mem.pc_in(id_ex_pc); ex_mem.rd_in(id_ex_rd);
        ex_mem.alu_result_in(alu_result); ex_mem.store_data_in(ex_store_data);
        ex_mem.mem_addr_in(ex_calculated_addr); ex_mem.reg_write_in(id_ex_reg_write);
        ex_mem.mem_read_in(id_ex_mem_read); ex_mem.mem_write_in(id_ex_mem_write);
        ex_mem.valid_in(id_ex_valid); ex_mem.wb_src_in(id_ex_wb_src);
        ex_mem.immediate_in(id_ex_immediate);
        ex_mem.inst_out(ex_mem_inst); ex_mem.pc_out(ex_mem_pc); ex_mem.rd_out(ex_mem_rd);
        ex_mem.alu_result_out(ex_mem_result); ex_mem.store_data_out(ex_mem_store);
        ex_mem.mem_addr_out(ex_mem_addr); ex_mem.reg_write_out(ex_mem_reg_write);
        ex_mem.mem_read_out(ex_mem_mem_read); ex_mem.mem_write_out(ex_mem_mem_write);
        ex_mem.valid_out(ex_mem_valid); ex_mem.wb_src_out(ex_mem_wb_src);
        ex_mem.immediate_out(ex_mem_immediate);

        mem_wb.clk(clk); mem_wb.rst(rst); mem_wb.flush(mem_wb_flush);
        mem_wb.inst_in(ex_mem_inst); mem_wb.rd_in(ex_mem_rd); mem_wb.wb_data_in(wb_data);
        mem_wb.reg_write_in(ex_mem_reg_write); mem_wb.valid_in(ex_mem_valid);
        mem_wb.wb_src_in(ex_mem_wb_src);
        mem_wb.inst_out(mem_wb_inst); mem_wb.rd_out(mem_wb_rd); mem_wb.wb_data_out(mem_wb_wb_data);
        mem_wb.reg_write_out(mem_wb_reg_write); mem_wb.valid_out(mem_wb_valid);
        mem_wb.wb_src_out(mem_wb_wb_src);

        SC_METHOD(drive_instruction_fetch);
        sensitive << if_pc;
        SC_METHOD(fetch_control);
        sensitive << if_inst << second_word << if_is_branch << if_predicted_taken
                  << stall << branch_flush << branch_taken << branch_target
                  << id_ex_pc << halt_request << halted;
        SC_METHOD(latch_fetch_pc);
        sensitive << clk.neg();
        SC_METHOD(fetch_instruction);
        sensitive << inst_rdata;
        SC_METHOD(decode_if_instruction);
        sensitive << if_inst;
        SC_METHOD(get_second_word);
        sensitive << inst_rdata2;
        SC_METHOD(decode_control);
        sensitive << if_id_inst << if_id_valid << if_id_second;
        SC_METHOD(execute_muxes);
        sensitive << id_ex_reg_a << id_ex_reg_b << forward_a << forward_b
                  << mem_wb_wb_data << ex_mem_result << ex_mem_wb_src
                  << ex_mem_immediate << mem_read_data << id_ex_inst << id_ex_funct;
        SC_METHOD(execute_branch_and_mem);
        sensitive << id_ex_inst << id_ex_funct << id_ex_valid << ex_a << ex_b
                  << id_ex_immediate << id_ex_pc << alu_result << flag_zero << flag_carry;
        SC_METHOD(drive_id_ex_flush);
        sensitive << stall << branch_flush << halt_request;
        SC_METHOD(drive_flag_enable);
        sensitive << id_ex_valid << id_ex_inst;
        SC_METHOD(drive_data_ram);
        sensitive << ex_mem_mem_read << ex_mem_mem_write << ex_mem_addr << ex_mem_store;
        SC_METHOD(writeback_mux);
        sensitive << ex_mem_wb_src << ex_mem_result << mem_read_data << ex_mem_immediate
                  << mem_wb_reg_write << mem_wb_rd << mem_wb_wb_data;
    }

    data_t get_reg(unsigned int i) const { return reg_bank.reg_q[i].read(); }
};
