# Arquitectura Harvard con pipeline de 5 etapas

## Arquitectura seleccionada

El microprocesador definitivo usa exclusivamente:

- 16 bits de datos.
- 12 bits de dirección.
- 16 bits por instrucción.
- ISA RISC de carga/almacenamiento.
- 8 registros generales R0-R7.
- Arquitectura Harvard.
- Pipeline IF, ID, EX, MEM y WB.
- Enteros sin punto flotante.
- Reset activo en alto.
- PC iniciado en `0x400`.

## Memoria Harvard

- `instruction_ram`: una única memoria física con dos puertos de lectura para la instrucción y su palabra adicional.
- `data_ram`: carga y almacenamiento de datos.
- No se duplica ni replica el contenido del programa.
- Las instrucciones y los datos tienen espacios de memoria independientes.
- No existe una FSM secuencial ni un bus Von Neumann.

## Etapas

- IF: búsqueda de instrucción mediante el PC.
- ID: decodificación y lectura del banco de registros.
- EX: ALU y evaluación de saltos.
- MEM: acceso a memoria de datos.
- WB: escritura al banco de registros.

## Riesgos

- Forwarding desde EX/MEM y MEM/WB.
- Stall de Load-Use.
- Flush por desvío tomado.
- Predictor dinámico básico de 1 bit por PC: consulta la tabla en IF, redirige el PC si predice tomado y compara/actualiza en EX.

## Top-level

El top-level es `ComputerPipeline` en `hardware/computer_pipeline.h`.

La traza principal se genera con `make test_pipeline` en `build/trace_pipeline.vcd`.

## Ensamblado de programas

`tools/assembler.h` implementa un ensamblador de dos pasadas para la ISA del
proyecto. Acepta mnemónicos, registros `R0`-`R7`, valores decimales o
hexadecimales, etiquetas, `.org` y `.word`. En la primera pasada calcula las
direcciones de las etiquetas; en la segunda genera las palabras que se cargan
en IMEM. Los saltos condicionales e incondicionales usan direcciones absolutas
de 12 bits, que el ensamblador resuelve a partir de las etiquetas.

La ALU incluye `MUL rd, rs`, que calcula `rd = rd * rs`. El resultado escrito
en el registro destino son los 16 bits bajos del producto y la bandera carry
se activa si el producto completo excede 16 bits. El programa de joyería usa
esta instrucción para multiplicar el peso por el precio y los factores de
acabado y prenda.

`hardware/multiplier16.h` implementa `MUL` estructuralmente: genera los
productos parciales con compuertas AND y los acumula mediante sumadores de 32
bits construidos con instancias de `FullAdder`. La unidad es combinacional, por
lo que `MUL` conserva su recorrido normal por las cinco etapas del pipeline.

El testbench carga las entradas y tablas en DMEM, ensambla
`programs/joyeria.asm`, copia el resultado a IMEM y deja que `ComputerPipeline`
ejecute el programa. Por tanto, las instrucciones del programa no son lógica
C++ del testbench: el procesador las busca, decodifica y ejecuta.
