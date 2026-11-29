#pragma once
#include <systemc.h>
#include "config.h"
#include "isa.h"

SC_MODULE(IF_ID) {
    sc_in<bool> clk, rst, stall, flush;
    sc_in<addr_t> pc_in;
    sc_in<inst_t> inst_in;
    sc_in<data_t> second_in;
    sc_in<bool> predicted_in;
    sc_out<addr_t> pc_out;
    sc_out<inst_t> inst_out;
    sc_out<data_t> second_out;
    sc_out<bool> predicted_out;
    sc_out<bool> valid_out;

    addr_t pc_reg; inst_t inst_reg; bool valid_reg, predicted_reg;
    data_t second_reg;

    void tick() {
        if (rst.read() || flush.read()) {
            pc_reg = 0; inst_reg = 0; second_reg = 0;
            valid_reg = false; predicted_reg = false;
        } else if (!stall.read()) {
            pc_reg = pc_in.read(); inst_reg = inst_in.read();
            second_reg = second_in.read(); predicted_reg = predicted_in.read();
            valid_reg = true;
        }
        pc_out.write(pc_reg); inst_out.write(inst_reg);
        second_out.write(second_reg); predicted_out.write(predicted_reg);
        valid_out.write(valid_reg);
    }

    SC_CTOR(IF_ID)
        : pc_reg(0), inst_reg(0), valid_reg(false), predicted_reg(false), second_reg(0) {
        SC_METHOD(tick); sensitive << clk.pos(); dont_initialize();
    }
};

SC_MODULE(ID_EX) {
    sc_in<bool> clk, rst, flush;
    sc_in<addr_t> pc_in;
    sc_in<inst_t> inst_in;
    sc_in<reg_idx_t> rd_in, rs_in;
    sc_in<sc_uint<6>> funct_in;
    sc_in<data_t> reg_a_in, reg_b_in, immediate_in;
    sc_in<bool> reg_write_in, mem_read_in, mem_write_in, valid_in, is_branch_in;
    sc_in<bool> predicted_in;
    sc_in<sc_uint<2>> wb_src_in;
    sc_in<sc_uint<4>> alu_op_in;

    sc_out<addr_t> pc_out;
    sc_out<inst_t> inst_out;
    sc_out<reg_idx_t> rd_out, rs_out;
    sc_out<sc_uint<6>> funct_out;
    sc_out<data_t> reg_a_out, reg_b_out, immediate_out;
    sc_out<bool> reg_write_out, mem_read_out, mem_write_out, valid_out, is_branch_out;
    sc_out<bool> predicted_out;
    sc_out<sc_uint<2>> wb_src_out;
    sc_out<sc_uint<4>> alu_op_out;

    addr_t pc_reg; inst_t inst_reg;
    reg_idx_t rd_reg, rs_reg; sc_uint<6> funct_reg;
    data_t reg_a_reg, reg_b_reg, immediate_reg;
    bool reg_write_reg, mem_read_reg, mem_write_reg, valid_reg, is_branch_reg, predicted_reg;
    sc_uint<2> wb_src_reg; sc_uint<4> alu_op_reg;

    void tick() {
        if (rst.read() || flush.read()) {
            pc_reg = 0; inst_reg = 0; rd_reg = 0; rs_reg = 0; funct_reg = 0;
            reg_a_reg = 0; reg_b_reg = 0; immediate_reg = 0;
            reg_write_reg = false; mem_read_reg = false; mem_write_reg = false;
            valid_reg = false; wb_src_reg = 0; alu_op_reg = 0;
            is_branch_reg = false; predicted_reg = false;
        } else {
            pc_reg = pc_in.read(); inst_reg = inst_in.read();
            rd_reg = rd_in.read(); rs_reg = rs_in.read(); funct_reg = funct_in.read();
            reg_a_reg = reg_a_in.read(); reg_b_reg = reg_b_in.read();
            immediate_reg = immediate_in.read();
            valid_reg = valid_in.read();
            predicted_reg = predicted_in.read();

            sc_uint<4> op = get_opcode(inst_in.read());
            sc_uint<6> fn = funct_in.read();
            reg_write_reg = false;
            mem_read_reg = false;
            mem_write_reg = false;
            wb_src_reg = 0;
            alu_op_reg = 0;
            is_branch_reg = (op == TIPO_J);

            if (op == TIPO_LDI) {
                reg_write_reg = true; wb_src_reg = 2;
            } else if (op == TIPO_R_MEM) {
                if (fn == FUNCT_LDA) {
                    reg_write_reg = true; mem_read_reg = true; wb_src_reg = 1;
                } else if (fn == FUNCT_STA) {
                    mem_write_reg = true;
                } else if (fn == FUNCT_MOV) {
                    reg_write_reg = true; wb_src_reg = 0; alu_op_reg = 0;
                }
            } else if (op == TIPO_R_ALU) {
                reg_write_reg = (fn != FUNCT_CMP);
                wb_src_reg = 0;
                alu_op_reg = (fn == FUNCT_CMP) ? 1u : fn.range(3, 0);
            }
        }
        pc_out.write(pc_reg); inst_out.write(inst_reg); rd_out.write(rd_reg); rs_out.write(rs_reg);
        funct_out.write(funct_reg); reg_a_out.write(reg_a_reg); reg_b_out.write(reg_b_reg);
        immediate_out.write(immediate_reg); reg_write_out.write(reg_write_reg);
        mem_read_out.write(mem_read_reg); mem_write_out.write(mem_write_reg);
        valid_out.write(valid_reg); wb_src_out.write(wb_src_reg); alu_op_out.write(alu_op_reg);
        is_branch_out.write(is_branch_reg); predicted_out.write(predicted_reg);
    }

    SC_CTOR(ID_EX) {
        pc_reg = 0; inst_reg = 0; rd_reg = 0; rs_reg = 0; funct_reg = 0;
        reg_a_reg = 0; reg_b_reg = 0; immediate_reg = 0;
        reg_write_reg = false; mem_read_reg = false; mem_write_reg = false;
        valid_reg = false; wb_src_reg = 0; alu_op_reg = 0;
        is_branch_reg = false; predicted_reg = false;
        SC_METHOD(tick); sensitive << clk.pos(); dont_initialize();
    }
};

SC_MODULE(EX_MEM) {
    sc_in<bool> clk, rst, flush;
    sc_in<inst_t> inst_in;
    sc_in<addr_t> pc_in;
    sc_in<reg_idx_t> rd_in;
    sc_in<data_t> alu_result_in, store_data_in;
    sc_in<addr_t> mem_addr_in;
    sc_in<bool> reg_write_in, mem_read_in, mem_write_in, valid_in;
    sc_in<sc_uint<2>> wb_src_in;
    sc_in<data_t> immediate_in;

    sc_out<inst_t> inst_out;
    sc_out<addr_t> pc_out;
    sc_out<reg_idx_t> rd_out;
    sc_out<data_t> alu_result_out, store_data_out;
    sc_out<addr_t> mem_addr_out;
    sc_out<bool> reg_write_out, mem_read_out, mem_write_out, valid_out;
    sc_out<sc_uint<2>> wb_src_out;
    sc_out<data_t> immediate_out;

    inst_t inst_reg; addr_t pc_reg, mem_addr_reg;
    reg_idx_t rd_reg; data_t alu_result_reg, store_data_reg, immediate_reg;
    bool reg_write_reg, mem_read_reg, mem_write_reg, valid_reg;
    sc_uint<2> wb_src_reg;

    void tick() {
        if (rst.read() || flush.read()) {
            inst_reg = 0; pc_reg = 0; rd_reg = 0; alu_result_reg = 0;
            store_data_reg = 0; mem_addr_reg = 0; immediate_reg = 0;
            reg_write_reg = false; mem_read_reg = false; mem_write_reg = false;
            valid_reg = false; wb_src_reg = 0;
        } else {
            inst_reg = inst_in.read(); pc_reg = pc_in.read(); rd_reg = rd_in.read();
            alu_result_reg = alu_result_in.read(); store_data_reg = store_data_in.read();
            mem_addr_reg = mem_addr_in.read(); reg_write_reg = reg_write_in.read();
            mem_read_reg = mem_read_in.read(); mem_write_reg = mem_write_in.read();
            valid_reg = valid_in.read(); wb_src_reg = wb_src_in.read();
            immediate_reg = immediate_in.read();
        }
        inst_out.write(inst_reg); pc_out.write(pc_reg); rd_out.write(rd_reg);
        alu_result_out.write(alu_result_reg); store_data_out.write(store_data_reg);
        mem_addr_out.write(mem_addr_reg); reg_write_out.write(reg_write_reg);
        mem_read_out.write(mem_read_reg); mem_write_out.write(mem_write_reg);
        valid_out.write(valid_reg); wb_src_out.write(wb_src_reg);
        immediate_out.write(immediate_reg);
    }

    SC_CTOR(EX_MEM) {
        inst_reg = 0; pc_reg = 0; rd_reg = 0; alu_result_reg = 0;
        store_data_reg = 0; mem_addr_reg = 0; immediate_reg = 0;
        reg_write_reg = false; mem_read_reg = false; mem_write_reg = false;
        valid_reg = false; wb_src_reg = 0;
        SC_METHOD(tick); sensitive << clk.pos(); dont_initialize();
    }
};

SC_MODULE(MEM_WB) {
    sc_in<bool> clk, rst, flush;
    sc_in<inst_t> inst_in;
    sc_in<reg_idx_t> rd_in;
    sc_in<data_t> wb_data_in;
    sc_in<bool> reg_write_in, valid_in;
    sc_in<sc_uint<2>> wb_src_in;

    sc_out<inst_t> inst_out;
    sc_out<reg_idx_t> rd_out;
    sc_out<data_t> wb_data_out;
    sc_out<bool> reg_write_out, valid_out;
    sc_out<sc_uint<2>> wb_src_out;

    inst_t inst_reg; reg_idx_t rd_reg; data_t wb_data_reg;
    bool reg_write_reg, valid_reg; sc_uint<2> wb_src_reg;

    void tick() {
        if (rst.read() || flush.read()) {
            inst_reg = 0; rd_reg = 0; wb_data_reg = 0;
            reg_write_reg = false; valid_reg = false; wb_src_reg = 0;
        } else {
            inst_reg = inst_in.read(); rd_reg = rd_in.read(); wb_data_reg = wb_data_in.read();
            reg_write_reg = reg_write_in.read(); valid_reg = valid_in.read();
            wb_src_reg = wb_src_in.read();
        }
        inst_out.write(inst_reg); rd_out.write(rd_reg); wb_data_out.write(wb_data_reg);
        reg_write_out.write(reg_write_reg); valid_out.write(valid_reg); wb_src_out.write(wb_src_reg);
    }

    SC_CTOR(MEM_WB) {
        inst_reg = 0; rd_reg = 0; wb_data_reg = 0;
        reg_write_reg = false; valid_reg = false; wb_src_reg = 0;
        SC_METHOD(tick); sensitive << clk.pos(); dont_initialize();
    }
};
