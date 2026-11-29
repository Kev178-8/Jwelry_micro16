#pragma once
#include <systemc.h>
#include "config.h"

// Dirección de inicio del PC tras reset (arquitectura: 0x400)
const addr_t PC_RESET_ADDR = 0x400;

// Program Counter de 12 bits.
// Síncrono (posedge). Prioridad: rst > load > en > mantener.
// Usa variable interna para evitar cadenas de delta en la lectura.
SC_MODULE(PC) {
    sc_in<bool>   clk;
    sc_in<bool>   rst;       // Reset activo en alto → pc = 0x400
    sc_in<bool>   en;        // Incremento: pc = pc + 1
    sc_in<bool>   load;      // Carga: pc = next_addr (prioridad sobre en)
    sc_in<addr_t> next_addr; // Dirección destino de un salto
    sc_out<addr_t> pc_out;   // PC actual

    addr_t pc_reg;           // Registro interno (no sc_signal)

    void tick() {
        if (rst.read()) {
            pc_reg = PC_RESET_ADDR;
        } else if (load.read()) {
            pc_reg = next_addr.read();
        } else if (en.read()) {
            pc_reg = pc_reg + 1u;
        }
        pc_out.write(pc_reg);
    }

    SC_CTOR(PC) {
        pc_reg = PC_RESET_ADDR;
        SC_METHOD(tick);
        sensitive << clk.pos();
        // Sin dont_initialize(): tick() dispara en t=0 con señales por defecto,
        // escribe pc_out = PC_RESET_ADDR desde el inicio de la simulación.
    }
};
