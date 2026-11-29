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
