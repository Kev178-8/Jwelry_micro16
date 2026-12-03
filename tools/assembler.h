#pragma once
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>
#include "isa.h"

namespace Assembler {

using Symbols = std::unordered_map<std::string, std::uint16_t>;

struct Word {
    std::uint16_t address;
    std::uint16_t value;
};

struct ProgramImage {
    std::uint16_t entry_address;
    std::vector<Word> words;
};

struct SourceLine {
    std::size_t number;
    std::string text;
};

inline std::string uppercase(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(),
                   [](unsigned char ch) { return static_cast<char>(std::toupper(ch)); });
    return value;
}

inline std::string trim(const std::string& value) {
    const std::string whitespace = " \t\r\n";
    const std::size_t first = value.find_first_not_of(whitespace);
    if (first == std::string::npos) return "";
    const std::size_t last = value.find_last_not_of(whitespace);
    return value.substr(first, last - first + 1);
}

inline std::vector<std::string> tokenize(std::string line) {
    for (char& ch : line) {
        if (ch == ',') ch = ' ';
    }

    std::istringstream stream(line);
    std::vector<std::string> result;
    std::string token;
    while (stream >> token) result.push_back(uppercase(token));
    return result;
}

inline std::string source_text(std::string line) {
    const std::size_t comment = line.find_first_of(";#");
    if (comment != std::string::npos) line.erase(comment);
    return trim(line);
}

inline std::uint32_t parse_value(const std::string& token,
                                 const Symbols& symbols,
                                 std::size_t line_number) {
    const std::string key = uppercase(token);
    const auto symbol = symbols.find(key);
    if (symbol != symbols.end()) return symbol->second;
    if (!key.empty() && key[0] == '-') {
        throw std::runtime_error("line " + std::to_string(line_number) +
                                 ": negative values are not supported");
    }

    try {
        std::size_t parsed = 0;
        const int base = key.size() > 2 && key[0] == '0' && key[1] == 'X' ? 16 : 10;
        const std::string digits = base == 16 ? key.substr(2) : key;
        const unsigned long value = std::stoul(digits, &parsed, base);
        if (parsed != digits.size()) throw std::invalid_argument("trailing characters");
        if (value > 0xFFFFFFFFUL) throw std::out_of_range("value too large");
        return static_cast<std::uint32_t>(value);
    } catch (const std::exception&) {
        throw std::runtime_error("line " + std::to_string(line_number) +
                                 ": unknown value '" + token + "'");
    }
}

inline unsigned int register_number(const std::string& token,
                                   std::size_t line_number) {
    if (token.size() < 2 || token[0] != 'R') {
        throw std::runtime_error("line " + std::to_string(line_number) +
                                 ": expected register R0-R7, got '" + token + "'");
    }

    const std::string digits = token.substr(1);
    std::size_t parsed = 0;
    unsigned long value = 0;
    try {
        value = std::stoul(digits, &parsed, 10);
    } catch (const std::exception&) {
        parsed = 0;
    }
    if (parsed != digits.size() || value > 7) {
        throw std::runtime_error("line " + std::to_string(line_number) +
                                 ": register out of range '" + token + "'");
    }
    return static_cast<unsigned int>(value);
}

inline unsigned int instruction_size(const std::string& mnemonic,
                                    std::size_t line_number) {
    if (mnemonic == "LDI" || mnemonic == "JMP" ||
        mnemonic == "JZ" || mnemonic == "JNC") return 2;

    if (mnemonic == "NOP" || mnemonic == "HLT" ||
        mnemonic == "MOV" || mnemonic == "LDA" || mnemonic == "STA" ||
        mnemonic == "ADD" || mnemonic == "SUB" || mnemonic == "AND" ||
        mnemonic == "OR" || mnemonic == "XOR" || mnemonic == "CMP" ||
        mnemonic == "MUL") return 1;

    throw std::runtime_error("line " + std::to_string(line_number) +
                             ": unknown instruction '" + mnemonic + "'");
}

inline void require_operands(const std::vector<std::string>& tokens,
                             std::size_t expected,
                             std::size_t line_number) {
    if (tokens.size() != expected + 1) {
        throw std::runtime_error("line " + std::to_string(line_number) +
                                 ": wrong number of operands for '" + tokens[0] + "'");
    }
}

inline ProgramImage assemble(std::istream& source,
                             const Symbols& external_symbols = Symbols()) {
    Symbols symbols;
    for (const auto& symbol : external_symbols) {
        symbols.emplace(uppercase(symbol.first), symbol.second);
    }

    std::vector<SourceLine> lines;
    std::string text;
    std::size_t line_number = 0;
    while (std::getline(source, text)) {
        ++line_number;
        text = source_text(text);
        if (!text.empty()) lines.push_back({line_number, text});
    }

    std::uint32_t address = 0;
    std::uint16_t entry_address = 0;
    bool entry_found = false;

    for (const SourceLine& line : lines) {
        std::string statement = line.text;
        const std::size_t colon = statement.find(':');
        if (colon != std::string::npos) {
            const std::string label = uppercase(trim(statement.substr(0, colon)));
            if (label.empty() || symbols.find(label) != symbols.end()) {
                throw std::runtime_error("line " + std::to_string(line.number) +
                                         ": invalid or duplicate label '" + label + "'");
            }
            if (address > 0xFFFu) {
                throw std::runtime_error("line " + std::to_string(line.number) +
                                         ": label address exceeds IMEM");
            }
            symbols.emplace(label, static_cast<std::uint16_t>(address));
            statement = trim(statement.substr(colon + 1));
            if (statement.empty()) continue;
        }

        const std::vector<std::string> tokens = tokenize(statement);
        if (tokens.empty()) continue;
        if (tokens[0] == ".ORG") {
            require_operands(tokens, 1, line.number);
            const std::uint32_t origin = parse_value(tokens[1], symbols, line.number);
            if (origin > 0xFFFu) {
                throw std::runtime_error("line " + std::to_string(line.number) +
                                         ": .org address exceeds 0xFFF");
            }
            address = origin;
            if (!entry_found) {
                entry_address = static_cast<std::uint16_t>(address);
                entry_found = true;
            }
        } else if (tokens[0] == ".WORD") {
            require_operands(tokens, 1, line.number);
            if (address > 0xFFFu) {
                throw std::runtime_error("line " + std::to_string(line.number) +
                                         ": program exceeds IMEM");
            }
            ++address;
        } else {
            const unsigned int size = instruction_size(tokens[0], line.number);
            if (address + size > 0x1000u) {
                throw std::runtime_error("line " + std::to_string(line.number) +
                                         ": program exceeds IMEM");
            }
            address += size;
        }
    }

    std::map<std::uint16_t, std::uint16_t> image;
    address = 0;
    for (const SourceLine& line : lines) {
        std::string statement = line.text;
        const std::size_t colon = statement.find(':');
        if (colon != std::string::npos) {
            statement = trim(statement.substr(colon + 1));
            if (statement.empty()) continue;
        }

        const std::vector<std::string> tokens = tokenize(statement);
        if (tokens.empty()) continue;
        if (tokens[0] == ".ORG") {
            address = parse_value(tokens[1], symbols, line.number);
            continue;
        }

        const auto emit = [&](std::uint16_t value) {
            const std::uint16_t location = static_cast<std::uint16_t>(address);
            if (!image.emplace(location, value).second) {
                throw std::runtime_error("line " + std::to_string(line.number) +
                                         ": overlapping word at address " +
                                         std::to_string(address));
            }
            ++address;
        };

        if (tokens[0] == ".WORD") {
            require_operands(tokens, 1, line.number);
            const std::uint32_t value = parse_value(tokens[1], symbols, line.number);
            if (value > 0xFFFFu) {
                throw std::runtime_error("line " + std::to_string(line.number) +
                                         ": .word value exceeds 16 bits");
            }
            emit(static_cast<std::uint16_t>(value));
            continue;
        }

        if (tokens[0] == "NOP" || tokens[0] == "HLT") {
            require_operands(tokens, 0, line.number);
            emit(asm_tipo_s(tokens[0] == "HLT" ? FUNCT_HLT : FUNCT_NOP).to_uint());
        } else if (tokens[0] == "LDI") {
            require_operands(tokens, 2, line.number);
            const unsigned int rd = register_number(tokens[1], line.number);
            const std::uint32_t value = parse_value(tokens[2], symbols, line.number);
            if (value > 0xFFFFu) {
                throw std::runtime_error("line " + std::to_string(line.number) +
                                         ": LDI immediate exceeds 16 bits");
            }
            emit(asm_tipo_ldi(rd).to_uint());
            emit(static_cast<std::uint16_t>(value));
        } else if (tokens[0] == "JMP" || tokens[0] == "JZ" || tokens[0] == "JNC") {
            require_operands(tokens, 1, line.number);
            const std::uint32_t target = parse_value(tokens[1], symbols, line.number);
            if (target > 0xFFFu) {
                throw std::runtime_error("line " + std::to_string(line.number) +
                                         ": jump target exceeds 12-bit address space");
            }
            sc_uint<6> funct = FUNCT_JMP;
            if (tokens[0] == "JZ") funct = FUNCT_JZ;
            else if (tokens[0] == "JNC") funct = FUNCT_JNC;
            emit(asm_tipo_j(funct).to_uint());
            emit(static_cast<std::uint16_t>(target));
        } else {
            require_operands(tokens, 2, line.number);
            const unsigned int rd = register_number(tokens[1], line.number);
            const unsigned int rs = register_number(tokens[2], line.number);
            if (tokens[0] == "MOV" || tokens[0] == "LDA" || tokens[0] == "STA") {
                sc_uint<6> funct = FUNCT_MOV;
                if (tokens[0] == "LDA") funct = FUNCT_LDA;
                else if (tokens[0] == "STA") funct = FUNCT_STA;
                emit(asm_tipo_mem(rd, rs, funct).to_uint());
            } else {
                sc_uint<6> funct = FUNCT_ADD;
                if (tokens[0] == "SUB") funct = FUNCT_SUB;
                else if (tokens[0] == "AND") funct = FUNCT_AND;
                else if (tokens[0] == "OR") funct = FUNCT_OR;
                else if (tokens[0] == "XOR") funct = FUNCT_XOR;
                else if (tokens[0] == "CMP") funct = FUNCT_CMP;
                else if (tokens[0] == "MUL") funct = FUNCT_MUL;
                emit(asm_tipo_alu(rd, rs, funct).to_uint());
            }
        }

    }

    ProgramImage result;
    result.entry_address = entry_address;
    for (const auto& word : image) result.words.push_back({word.first, word.second});
    return result;
}

}
