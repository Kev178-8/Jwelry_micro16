#pragma once
#include <systemc.h>
#include "config.h"
#include "isa.h"

// Decodificador de instrucciones (combinacional).
// Recibe la palabra de instrucción de 16 bits y extrae sus cuatro campos.
// No tiene estado; los cambios en inst se propagan en el mismo delta cycle.
SC_MODULE(Decoder) {
    sc_in<inst_t>    inst;    // Instrucción de 16 bits
    sc_out<opcode_t> opcode;  // bits [15:12]
    sc_out<reg_idx_t> rd;     // bits [11:9]  registro destino
    sc_out<reg_idx_t> rs;     // bits [8:6]   registro fuente
    sc_out<sc_uint<6>> funct; // bits [5:0]   función / inmediato

    void decode() {
        sc_uint<16> i = inst.read();
        opcode.write(get_opcode(i));
        rd.write    (get_rd(i));
        rs.write    (get_rs(i));
        funct.write (get_funct(i));
    }

    SC_CTOR(Decoder) {
        SC_METHOD(decode);
        sensitive << inst;
    }
};
