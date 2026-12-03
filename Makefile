CXX        := g++
CXXFLAGS   := -std=c++20 -Wall -Wextra -Ihardware -I.
LDFLAGS    := -lsystemc
BUILD_DIR  := build

ADDER_BIN  := $(BUILD_DIR)/test_adder.exe
ADDER_SRCS := tests/test_adder.cpp
ADDER_DEPS := hardware/config.h hardware/full_adder.h hardware/adder16.h

MEM_BIN    := $(BUILD_DIR)/test_memory.exe
MEM_SRCS   := tests/test_memory.cpp
MEM_DEPS   := hardware/config.h hardware/register_bank.h hardware/ram.h

ALU_BIN    := $(BUILD_DIR)/test_alu.exe
ALU_SRCS   := tests/test_alu.cpp
ALU_DEPS   := hardware/config.h hardware/full_adder.h hardware/adder16.h \
              hardware/multiplier16.h hardware/alu.h

DEC_BIN    := $(BUILD_DIR)/test_decode.exe
DEC_SRCS   := tests/test_decode.cpp
DEC_DEPS   := hardware/config.h hardware/isa.h hardware/decoder.h hardware/pc.h

PIPE_BIN   := $(BUILD_DIR)/test_pipeline.exe
PIPE_SRCS  := tests/test_pipeline.cpp
PIPE_DEPS  := hardware/config.h hardware/isa.h hardware/pc.h hardware/ram.h \
              hardware/decoder.h hardware/register_bank.h hardware/alu.h \
              hardware/multiplier16.h \
              hardware/computer_pipeline.h hardware/pipeline_regs.h \
              hardware/forwarding_unit.h hardware/hazard_unit.h \
              hardware/branch_predictor.h hardware/instruction_memory.h \
              hardware/flag_register.h hardware/halt_unit.h \
              hardware/pipeline_trace.h

PIPE_FEATURES_BIN   := $(BUILD_DIR)/test_pipeline_features.exe
PIPE_FEATURES_SRCS  := tests/test_pipeline_features.cpp
PIPE_FEATURES_DEPS  := $(PIPE_DEPS) tools/assembler.h

JOYERIA_BIN   := $(BUILD_DIR)/test_joyeria.exe
JOYERIA_SRCS  := tests/test_joyeria.cpp
JOYERIA_DEPS  := $(PIPE_DEPS) jewelry_config.h tools/assembler.h \
                 programs/joyeria.asm

ISA_BIN   := $(BUILD_DIR)/test_isa.exe
ISA_SRCS  := tests/test_isa.cpp
ISA_DEPS  := $(PIPE_DEPS) tools/assembler.h programs/isa_demo.asm

ifeq ($(shell echo %OS%),Windows_NT)
    MKDIR_BUILD := if not exist $(BUILD_DIR) mkdir $(BUILD_DIR)
    RUN_PREFIX  :=
    CLEAN_CMD   := if exist $(BUILD_DIR)\*.exe del /Q $(BUILD_DIR)\*.exe & if exist $(BUILD_DIR)\*.vcd del /Q $(BUILD_DIR)\*.vcd
else
    MKDIR_BUILD := mkdir -p $(BUILD_DIR)
    RUN_PREFIX  := ./
    CLEAN_CMD   := rm -f $(BUILD_DIR)/*.exe $(BUILD_DIR)/*.vcd
endif

.PHONY: all test_adder test_memory test_alu test_decode test_pipeline test_pipeline_features test_joyeria test_isa clean

all: test_pipeline test_pipeline_features

$(BUILD_DIR):
	$(MKDIR_BUILD)

$(ADDER_BIN): $(ADDER_SRCS) $(ADDER_DEPS) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(ADDER_SRCS) -o $(ADDER_BIN) $(LDFLAGS)

test_adder: $(ADDER_BIN)
	cd $(BUILD_DIR) && $(RUN_PREFIX)test_adder.exe

$(MEM_BIN): $(MEM_SRCS) $(MEM_DEPS) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(MEM_SRCS) -o $(MEM_BIN) $(LDFLAGS)

test_memory: $(MEM_BIN)
	cd $(BUILD_DIR) && $(RUN_PREFIX)test_memory.exe

$(ALU_BIN): $(ALU_SRCS) $(ALU_DEPS) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(ALU_SRCS) -o $(ALU_BIN) $(LDFLAGS)

test_alu: $(ALU_BIN)
	cd $(BUILD_DIR) && $(RUN_PREFIX)test_alu.exe

$(DEC_BIN): $(DEC_SRCS) $(DEC_DEPS) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(DEC_SRCS) -o $(DEC_BIN) $(LDFLAGS)

test_decode: $(DEC_BIN)
	cd $(BUILD_DIR) && $(RUN_PREFIX)test_decode.exe

$(PIPE_BIN): $(PIPE_SRCS) $(PIPE_DEPS) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(PIPE_SRCS) -o $(PIPE_BIN) $(LDFLAGS)

test_pipeline: $(PIPE_BIN)
	cd $(BUILD_DIR) && $(RUN_PREFIX)test_pipeline.exe

$(PIPE_FEATURES_BIN): $(PIPE_FEATURES_SRCS) $(PIPE_FEATURES_DEPS) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(PIPE_FEATURES_SRCS) -o $(PIPE_FEATURES_BIN) $(LDFLAGS)

test_pipeline_features: $(PIPE_FEATURES_BIN)
	cd $(BUILD_DIR) && $(RUN_PREFIX)test_pipeline_features.exe

$(JOYERIA_BIN): $(JOYERIA_SRCS) $(JOYERIA_DEPS) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(JOYERIA_SRCS) -o $(JOYERIA_BIN) $(LDFLAGS)

test_joyeria: $(JOYERIA_BIN)
	cd $(BUILD_DIR) && $(RUN_PREFIX)test_joyeria.exe

$(ISA_BIN): $(ISA_SRCS) $(ISA_DEPS) | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(ISA_SRCS) -o $(ISA_BIN) $(LDFLAGS)

test_isa: $(ISA_BIN)
	cd $(BUILD_DIR) && $(RUN_PREFIX)test_isa.exe

clean:
	$(CLEAN_CMD)
