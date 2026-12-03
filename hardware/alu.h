#pragma once
#include <systemc.h>
#include "config.h"
#include "adder16.h"
#include "multiplier16.h"

// ALU combinacional de 16 bits
// alu_op: 0=ADD, 1=SUB, 2=AND, 3=OR, 4=XOR, 5=NOT, 6=MUL
// Para ADD/SUB se reutiliza el Adder16 ya construido.
// Para SUB: carry=1 indica borrow (underflow sin signo, A < B).
SC_MODULE(ALU) {
    sc_in<sc_uint<16>>  a;
    sc_in<sc_uint<16>>  b;
    sc_in<sc_uint<4>>   alu_op;
    sc_out<sc_uint<16>> result;
    sc_out<bool>        zero;
    sc_out<bool>        negative;
    sc_out<bool>        carry;

    // Señales internas hacia el Adder16
    sc_signal<sc_uint<16>> add_a;
    sc_signal<sc_uint<16>> add_b;
    sc_signal<bool>        add_cin;
    sc_signal<sc_uint<16>> add_sum;
    sc_signal<bool>        add_cout;
    sc_signal<sc_uint<32>> mul_product;

    Adder16* adder;
    Multiplier16* multiplier;

    // Dirige las entradas del sumador según la operación (combinacional)
    void drive_adder() {
        sc_uint<4> op = alu_op.read();
        add_a.write(a.read());
        if (op == 1u) {
            // SUB: A + (~B) + 1  (complemento a dos de B)
            add_b.write(~b.read());
            add_cin.write(true);
        } else {
            // ADD (y resto de operaciones no usan el sumador)
            add_b.write(b.read());
            add_cin.write(false);
        }
    }

    // Calcula resultado y banderas (combinacional)
    void compute() {
        sc_uint<4>  op    = alu_op.read();
        sc_uint<16> a_val = a.read();
        sc_uint<16> b_val = b.read();
        sc_uint<16> res   = 0;
        bool        c     = false;

        switch (op.to_uint()) {
        case 0:  // ADD
            res = add_sum.read();
            c   = add_cout.read();
            break;
        case 1:  // SUB — carry=1 indica borrow (A < B sin signo)
            res = add_sum.read();
            c   = !add_cout.read();
            break;
        case 2:  // AND
            res = a_val & b_val;
            break;
        case 3:  // OR
            res = a_val | b_val;
            break;
        case 4:  // XOR
            res = a_val ^ b_val;
            break;
        case 5:  // NOT (ignora b)
            res = ~a_val;
            break;
        case 6: // MUL: resultado bajo de 16 bits; carry indica producto > 16 bits
            res = mul_product.read().range(15, 0);
            c = mul_product.read().range(31, 16) != 0u;
            break;
        default:
            res = 0;
        }

        result.write(res);
        zero.write(res == 0u);
        negative.write(static_cast<bool>(res[15]));
        carry.write(c);
    }

    SC_CTOR(ALU) {
        adder = new Adder16("adder");
        adder->a(add_a);
        adder->b(add_b);
        adder->cin(add_cin);
        adder->sum(add_sum);
        adder->cout(add_cout);

        multiplier = new Multiplier16("multiplier");
        multiplier->a(a);
        multiplier->b(b);
        multiplier->product(mul_product);

        SC_METHOD(drive_adder);
        sensitive << a << b << alu_op;

        SC_METHOD(compute);
        sensitive << a << b << alu_op << add_sum << add_cout << mul_product;
    }

    ~ALU() {
        delete adder;
        delete multiplier;
    }
};
