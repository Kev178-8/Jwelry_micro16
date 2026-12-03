#pragma once
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <systemc.h>
#include "config.h"
#include "isa.h"

SC_MODULE(PipelineConsoleTrace) {
    sc_in<bool> clk, rst, stall, flush, halted;
    sc_in<addr_t> pc;
    sc_in<inst_t> fetch_inst, id_inst, ex_inst, mem_inst, wb_inst;
    sc_in<bool> id_valid, ex_valid, mem_valid, wb_valid;
    sc_in<data_t> reg0, reg1, reg2;

    unsigned int cycle;
    bool header_printed;
    bool finished;

    static std::string format_instruction(inst_t inst, bool valid) {
        if (!valid) return "---- BUBBLE";

        std::ostringstream cell;
        cell << "0x" << std::uppercase << std::hex << std::setfill('0')
             << std::setw(4) << inst.to_uint() << ' '
             << instruction_mnemonic(inst);
        return cell.str();
    }

    void print_header() {
        std::cout << "| Ciclo |   PC   | IF (hex nombre) | ID (hex nombre) | "
                     "EX (hex nombre) | MEM (hex nombre) | WB (hex nombre) "
                     "|  R0  |  R1  |  R2  | Flush | Stall |\n"
                  << "|------:|:------:|:---------------:|:---------------:|"
                     ":---------------:|:----------------:|:---------------:"
                     "|:----:|:----:|:----:|:-----:|:-----:|\n";
        header_printed = true;
    }

    void print_cell(const std::string& value, int width) {
        std::cout << ' ' << std::left << std::setfill(' ')
                  << std::setw(width) << value << " |";
    }

    void print_cycle() {
        if (rst.read()) {
            cycle = 0;
            header_printed = false;
            finished = false;
            return;
        }
        if (finished) return;
        if (!header_printed) print_header();

        ++cycle;
        std::cout << std::dec << std::setfill(' ') << std::right
                  << "| " << std::setw(5) << cycle
                  << " | 0x" << std::uppercase << std::hex << std::setfill('0')
                  << std::setw(3) << pc.read().to_uint() << " |";
        print_cell(format_instruction(fetch_inst.read(), true), 15);
        print_cell(format_instruction(id_inst.read(), id_valid.read()), 15);
        print_cell(format_instruction(ex_inst.read(), ex_valid.read()), 15);
        print_cell(format_instruction(mem_inst.read(), mem_valid.read()), 16);
        print_cell(format_instruction(wb_inst.read(), wb_valid.read()), 15);
        std::cout << std::right << std::setfill('0')
                  << " 0x" << std::setw(4) << reg0.read().to_uint()
                  << " | 0x" << std::setw(4) << reg1.read().to_uint()
                  << " | 0x" << std::setw(4) << reg2.read().to_uint()
                  << " | " << std::dec << std::setfill(' ')
                  << (flush.read() ? 1 : 0)
                  << " | " << (stall.read() ? 1 : 0) << " |\n";

        if (halted.read()) finished = true;
    }

    void sample_cycles() {
        while (true) {
            wait(clk.negedge_event());
            wait(SC_ZERO_TIME);
            wait(SC_ZERO_TIME);
            wait(SC_ZERO_TIME);
            wait(SC_ZERO_TIME);
            print_cycle();
        }
    }

    SC_CTOR(PipelineConsoleTrace)
        : cycle(0), header_printed(false), finished(false) {
        SC_THREAD(sample_cycles);
    }
};
