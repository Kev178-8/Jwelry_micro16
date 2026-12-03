# Microprocesador de 16 bits en SystemC (Presupuestos de Joyería)

Proyecto en C++ / SystemC para el diseño modular de un microprocesador de 16 bits orientado al cálculo de presupuestos de joyería.

Arquitectura definitiva: pipeline Harvard de cinco etapas.

## Estructura

```text
Jwelry_micro16/
├── hardware/
│   ├── config.h       # Anchos y tipos derivados (16-bit data, 12-bit addr)
│   ├── full_adder.h     # Sumador completo de 1 bit (compuertas puras)
│   ├── adder16.h        # Sumador de 16 bits (16 instancias de FullAdder)
│   ├── multiplier16.h   # Multiplicador combinacional de productos parciales
│   ├── register_bank.h  # Banco de 8 registros (R0-R7)
│   ├── ram.h            # RAM de datos
│   ├── instruction_memory.h # RAM de instrucciones con dos puertos de lectura
│   ├── computer_pipeline.h # Top-level pipeline Harvard de 5 etapas
│   ├── pipeline_regs.h  # IF/ID, ID/EX, EX/MEM y MEM/WB
│   ├── forwarding_unit.h
│   ├── hazard_unit.h
│   ├── branch_predictor.h
│   ├── flag_register.h
│   ├── halt_unit.h
│   └── pipeline_trace.h # Traza automática de cada ciclo de simulación
├── tests/
│   ├── test_adder.cpp
│   ├── test_memory.cpp
│   ├── test_alu.cpp
│   ├── test_decode.cpp
│   ├── test_pipeline.cpp
│   ├── test_pipeline_features.cpp
│   ├── test_joyeria.cpp
│   └── test_isa.cpp
├── programs/
│   ├── joyeria.asm    # Programa fuente con etiquetas
│   └── isa_demo.asm   # Demostración de todas las instrucciones
├── tools/
│   └── assembler.h    # Ensamblador de la ISA para IMEM
├── jewelry_config.h # Precios, factores, categorías y mapa de DMEM
├── build/             # Ejecutables (.exe) y trazas VCD (.vcd)
├── docs/
│   └── 00_ARCHITECTURE.md
├── Makefile
└── README.md
```

## Compilación y simulación

```sh
make              # Compila y ejecuta el test del pipeline
make test_adder   # Compila y ejecuta tests/test_adder.cpp desde build/ (genera build/test_adder.vcd)
make test_memory  # Compila y ejecuta tests/test_memory.cpp desde build/ (genera build/test_memory.vcd)
make test_alu     # Compila y ejecuta tests/test_alu.cpp
make test_decode  # Compila y ejecuta tests/test_decode.cpp
make test_pipeline # Compila y ejecuta tests/test_pipeline.cpp desde build/ (genera build/trace_pipeline.vcd)
make test_pipeline_features # Verifica STA, LDA/ADD, CMP/JZ, CMP/JNC, MUL y HLT (genera build/trace_pipeline_features.vcd)
make test_joyeria # Calcula un presupuesto desde DMEM/IMEM (genera build/trace_joyeria.vcd)
make test_isa     # Ensambla y ejecuta programs/isa_demo.asm (genera build/trace_isa.vcd)
make clean        # Elimina ejecutables y trazas en build/
```

`make test_joyeria` ensambla `programs/joyeria.asm`, resuelve sus etiquetas,
carga las palabras resultantes en IMEM y ejecuta el pipeline hasta `HLT`.
El programa calcula el presupuesto con instrucciones `MUL` y lo guarda en R1.
Para cambiarlo o agregar instrucciones de demostración, se edita el `.asm`, no
las direcciones de IMEM del testbench.

El ensamblador admite `LDI`, operaciones de ALU (`ADD`, `SUB`, `AND`, `OR`,
`XOR`, `CMP`, `MUL`), `MOV`, `LDA`, `STA`, `JMP`, `JZ`, `JNC`, `NOP`, `HLT`,
etiquetas, `.org`, `.word` y símbolos de direcciones que el testbench
proporciona desde `jewelry_config.h`. Las operaciones de dos registros usan
el primer registro como destino: por ejemplo, `MUL R0, R1` calcula
`R0 = R0 * R1`. El producto se trunca a 16 bits; carry indica que el resultado
completo no cabe en esos 16 bits.
Por ejemplo:

```asm
inicio:
    LDI R6, 5
    ADD R0, R6
    MUL R0, R6
    JZ fin
    JMP inicio
fin:
    HLT
```
