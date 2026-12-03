#include <fstream>
#include <iostream>
#include <unordered_map>
#include <systemc.h>
#include "computer_pipeline.h"
#include "jewelry_config.h"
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

    const JewelryConfig::Word weight = 2;
    const JewelryConfig::Material material = JewelryConfig::Material::Steel;
    const JewelryConfig::Design design = JewelryConfig::Design::Engraved;
    const JewelryConfig::Garment garment = JewelryConfig::Garment::Ring;

    cpu.data_ram.ram[JewelryConfig::WEIGHT_ADDRESS] = weight;
    cpu.data_ram.ram[JewelryConfig::MATERIAL_ADDRESS] =
        static_cast<JewelryConfig::Word>(material);
    cpu.data_ram.ram[JewelryConfig::DESIGN_ADDRESS] =
        static_cast<JewelryConfig::Word>(design);
    cpu.data_ram.ram[JewelryConfig::GARMENT_ADDRESS] =
        static_cast<JewelryConfig::Word>(garment);

    for (std::size_t i = 0; i < JewelryConfig::MATERIALS.size(); ++i) {
        cpu.data_ram.ram[JewelryConfig::MATERIAL_PRICES_BASE + i] =
            JewelryConfig::MATERIALS[i].price_usd_per_gram;
    }
    for (std::size_t i = 0; i < JewelryConfig::DESIGNS.size(); ++i) {
        cpu.data_ram.ram[JewelryConfig::DESIGN_FACTORS_BASE + i] =
            JewelryConfig::DESIGNS[i].factor;
    }
    for (std::size_t i = 0; i < JewelryConfig::GARMENTS.size(); ++i) {
        cpu.data_ram.ram[JewelryConfig::GARMENT_FACTORS_BASE + i] =
            JewelryConfig::GARMENTS[i].factor;
    }

    Assembler::Symbols symbols{
        {"WEIGHT_ADDRESS", JewelryConfig::WEIGHT_ADDRESS},
        {"MATERIAL_ADDRESS", JewelryConfig::MATERIAL_ADDRESS},
        {"DESIGN_ADDRESS", JewelryConfig::DESIGN_ADDRESS},
        {"GARMENT_ADDRESS", JewelryConfig::GARMENT_ADDRESS},
        {"MATERIAL_PRICES_BASE", JewelryConfig::MATERIAL_PRICES_BASE},
        {"DESIGN_FACTORS_BASE", JewelryConfig::DESIGN_FACTORS_BASE},
        {"GARMENT_FACTORS_BASE", JewelryConfig::GARMENT_FACTORS_BASE}
    };

    std::ifstream source("../programs/joyeria.asm");
    if (!source) {
        std::cerr << "ERROR: no se pudo abrir ../programs/joyeria.asm\n";
        return 1;
    }

    Assembler::ProgramImage program;
    try {
        program = Assembler::assemble(source, symbols);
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
    sc_trace(trace, cpu.reg_bank.reg_q[1], "R1_budget");

    rst.write(true);
    sc_start(10, SC_NS);
    rst.write(false);
    sc_start(10000, SC_NS);
    sc_close_vcd_trace_file(trace);

    const std::uint32_t reported_budget = cpu.get_reg(1).to_uint();
    std::cout << "PRESUPUESTO DE LA PRENDA: $"
              << reported_budget << " USD\n";
    return 0;
}
