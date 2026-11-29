#include <iomanip>
#include <iostream>
#include <systemc.h>
#include "computer_pipeline.h"
#include "jewelry_config.h"

SC_MODULE(StopAtHalt) {
    sc_in<bool> clk;
    sc_in<bool> halted;

    void stop_when_halted() {
        wait(halted.posedge_event());
        wait(clk.negedge_event());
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

    cpu.data_ram.ram[JewelryConfig::WEIGHT_ADDRESS] = 2;
    cpu.data_ram.ram[JewelryConfig::MATERIAL_ADDRESS] =
        static_cast<JewelryConfig::Word>(JewelryConfig::Material::Steel);
    cpu.data_ram.ram[JewelryConfig::DESIGN_ADDRESS] =
        static_cast<JewelryConfig::Word>(JewelryConfig::Design::Engraved);
    cpu.data_ram.ram[JewelryConfig::GARMENT_ADDRESS] =
        static_cast<JewelryConfig::Word>(JewelryConfig::Garment::Ring);

    cpu.data_ram.ram[JewelryConfig::MATERIAL_PRICES_BASE + JewelryConfig::index(JewelryConfig::Material::Gold)] = JewelryConfig::MATERIALS[JewelryConfig::index(JewelryConfig::Material::Gold)].price_usd_per_gram;
    cpu.data_ram.ram[JewelryConfig::MATERIAL_PRICES_BASE + JewelryConfig::index(JewelryConfig::Material::Silver)] = JewelryConfig::MATERIALS[JewelryConfig::index(JewelryConfig::Material::Silver)].price_usd_per_gram;
    cpu.data_ram.ram[JewelryConfig::MATERIAL_PRICES_BASE + JewelryConfig::index(JewelryConfig::Material::Platinum)] = JewelryConfig::MATERIALS[JewelryConfig::index(JewelryConfig::Material::Platinum)].price_usd_per_gram;
    cpu.data_ram.ram[JewelryConfig::MATERIAL_PRICES_BASE + JewelryConfig::index(JewelryConfig::Material::Steel)] =JewelryConfig::MATERIALS[JewelryConfig::index(JewelryConfig::Material::Steel)].price_usd_per_gram;

    cpu.data_ram.ram[JewelryConfig::DESIGN_FACTORS_BASE +
                     JewelryConfig::index(JewelryConfig::Design::Plain)] =
        JewelryConfig::DESIGNS[JewelryConfig::index(JewelryConfig::Design::Plain)].factor;
    cpu.data_ram.ram[JewelryConfig::DESIGN_FACTORS_BASE +
                     JewelryConfig::index(JewelryConfig::Design::Engraved)] =
        JewelryConfig::DESIGNS[JewelryConfig::index(JewelryConfig::Design::Engraved)].factor;
    cpu.data_ram.ram[JewelryConfig::DESIGN_FACTORS_BASE +
                     JewelryConfig::index(JewelryConfig::Design::Gemstones)] =
        JewelryConfig::DESIGNS[JewelryConfig::index(JewelryConfig::Design::Gemstones)].factor;

    cpu.data_ram.ram[JewelryConfig::GARMENT_FACTORS_BASE +
                     JewelryConfig::index(JewelryConfig::Garment::Ring)] =
        JewelryConfig::GARMENTS[JewelryConfig::index(JewelryConfig::Garment::Ring)].factor;
    cpu.data_ram.ram[JewelryConfig::GARMENT_FACTORS_BASE +
                     JewelryConfig::index(JewelryConfig::Garment::Chain)] =
        JewelryConfig::GARMENTS[JewelryConfig::index(JewelryConfig::Garment::Chain)].factor;
    cpu.data_ram.ram[JewelryConfig::GARMENT_FACTORS_BASE +
                     JewelryConfig::index(JewelryConfig::Garment::Bracelet)] =
        JewelryConfig::GARMENTS[JewelryConfig::index(JewelryConfig::Garment::Bracelet)].factor;

    cpu.instruction_ram.ram[0x400] = asm_tipo_ldi(4);
    cpu.instruction_ram.ram[0x401] = 0;
    cpu.instruction_ram.ram[0x402] = asm_tipo_ldi(7);
    cpu.instruction_ram.ram[0x403] = 1;
    cpu.instruction_ram.ram[0x404] = asm_tipo_ldi(3);
    cpu.instruction_ram.ram[0x405] = JewelryConfig::WEIGHT_ADDRESS;
    cpu.instruction_ram.ram[0x406] = asm_tipo_mem(1, 3, FUNCT_LDA);
    cpu.instruction_ram.ram[0x407] = asm_tipo_ldi(3);
    cpu.instruction_ram.ram[0x408] = JewelryConfig::MATERIAL_ADDRESS;
    cpu.instruction_ram.ram[0x409] = asm_tipo_mem(5, 3, FUNCT_LDA);
    cpu.instruction_ram.ram[0x40A] = asm_tipo_ldi(3);
    cpu.instruction_ram.ram[0x40B] = JewelryConfig::MATERIAL_PRICES_BASE;
    cpu.instruction_ram.ram[0x40C] = asm_tipo_alu(3, 5, FUNCT_ADD);
    cpu.instruction_ram.ram[0x40D] = asm_tipo_mem(2, 3, FUNCT_LDA);

    cpu.instruction_ram.ram[0x40E] = asm_tipo_alu(2, 4, FUNCT_CMP);
    cpu.instruction_ram.ram[0x40F] = asm_tipo_j(FUNCT_JZ);
    cpu.instruction_ram.ram[0x410] = 0x0415;
    cpu.instruction_ram.ram[0x411] = asm_tipo_alu(0, 1, FUNCT_ADD);
    cpu.instruction_ram.ram[0x412] = asm_tipo_alu(2, 7, FUNCT_SUB);
    cpu.instruction_ram.ram[0x413] = asm_tipo_j(FUNCT_JMP);
    cpu.instruction_ram.ram[0x414] = 0x040E;

    cpu.instruction_ram.ram[0x415] = asm_tipo_ldi(3);
    cpu.instruction_ram.ram[0x416] = JewelryConfig::DESIGN_ADDRESS;
    cpu.instruction_ram.ram[0x417] = asm_tipo_mem(5, 3, FUNCT_LDA);
    cpu.instruction_ram.ram[0x418] = asm_tipo_ldi(3);
    cpu.instruction_ram.ram[0x419] = JewelryConfig::DESIGN_FACTORS_BASE;
    cpu.instruction_ram.ram[0x41A] = asm_tipo_alu(3, 5, FUNCT_ADD);
    cpu.instruction_ram.ram[0x41B] = asm_tipo_mem(2, 3, FUNCT_LDA);
    cpu.instruction_ram.ram[0x41C] = asm_tipo_mem(1, 0, FUNCT_MOV);
    cpu.instruction_ram.ram[0x41D] = asm_tipo_ldi(0);
    cpu.instruction_ram.ram[0x41E] = 0;

    cpu.instruction_ram.ram[0x41F] = asm_tipo_alu(2, 4, FUNCT_CMP);
    cpu.instruction_ram.ram[0x420] = asm_tipo_j(FUNCT_JZ);
    cpu.instruction_ram.ram[0x421] = 0x0426;
    cpu.instruction_ram.ram[0x422] = asm_tipo_alu(0, 1, FUNCT_ADD);
    cpu.instruction_ram.ram[0x423] = asm_tipo_alu(2, 7, FUNCT_SUB);
    cpu.instruction_ram.ram[0x424] = asm_tipo_j(FUNCT_JMP);
    cpu.instruction_ram.ram[0x425] = 0x041F;

    cpu.instruction_ram.ram[0x426] = asm_tipo_ldi(3);
    cpu.instruction_ram.ram[0x427] = JewelryConfig::GARMENT_ADDRESS;
    cpu.instruction_ram.ram[0x428] = asm_tipo_mem(5, 3, FUNCT_LDA);
    cpu.instruction_ram.ram[0x429] = asm_tipo_ldi(3);
    cpu.instruction_ram.ram[0x42A] = JewelryConfig::GARMENT_FACTORS_BASE;
    cpu.instruction_ram.ram[0x42B] = asm_tipo_alu(3, 5, FUNCT_ADD);
    cpu.instruction_ram.ram[0x42C] = asm_tipo_mem(2, 3, FUNCT_LDA);
    cpu.instruction_ram.ram[0x42D] = asm_tipo_mem(1, 0, FUNCT_MOV);
    cpu.instruction_ram.ram[0x42E] = asm_tipo_ldi(0);
    cpu.instruction_ram.ram[0x42F] = 0;

    cpu.instruction_ram.ram[0x430] = asm_tipo_alu(2, 4, FUNCT_CMP);
    cpu.instruction_ram.ram[0x431] = asm_tipo_j(FUNCT_JZ);
    cpu.instruction_ram.ram[0x432] = 0x0437;
    cpu.instruction_ram.ram[0x433] = asm_tipo_alu(0, 1, FUNCT_ADD);
    cpu.instruction_ram.ram[0x434] = asm_tipo_alu(2, 7, FUNCT_SUB);
    cpu.instruction_ram.ram[0x435] = asm_tipo_j(FUNCT_JMP);
    cpu.instruction_ram.ram[0x436] = 0x0430;
    cpu.instruction_ram.ram[0x437] = asm_tipo_s(FUNCT_HLT);

    sc_trace_file* trace = sc_create_vcd_trace_file("trace_joyeria");
    trace->set_time_unit(1, SC_NS);
    sc_trace(trace, clk, "clk");
    sc_trace(trace, rst, "rst");
    sc_trace(trace, cpu.pc_out, "PC");
    sc_trace(trace, cpu.id_ex_inst, "EX_instruction");
    sc_trace(trace, cpu.ex_mem_inst, "MEM_instruction");
    sc_trace(trace, cpu.mem_wb_inst, "WB_instruction");
    sc_trace(trace, cpu.stall, "STALL");
    sc_trace(trace, cpu.branch_flush, "FLUSH");
    sc_trace(trace, cpu.halted, "HALTED");
    sc_trace(trace, cpu.reg_bank.reg_q[0], "R0_result");

    rst.write(true);
    sc_start(10, SC_NS);
    rst.write(false);
    sc_start(10000, SC_NS);
    sc_close_vcd_trace_file(trace);

    const unsigned int result = cpu.get_reg(0).to_uint();
    const bool success = result;
    if (success) {
        std::cout << "PRESUPUESTO JOYERIA (4 ENTRADAS): $"
                  << result << " USD\n";
    } else {
        std::cerr << "ERROR: HLT=" << cpu.halted.read()
                  << ", R0=0x" << std::uppercase << std::hex
                  << std::setw(4) << std::setfill('0') << result
                  << " (esperado 0x01C2)\n";
    }

    return success ? 0 : 1;
}
