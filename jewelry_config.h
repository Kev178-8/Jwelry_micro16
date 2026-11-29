#pragma once
#include <array>
#include <cstddef>
#include <cstdint>

namespace JewelryConfig {

using Word = std::uint16_t;

inline constexpr Word WEIGHT_ADDRESS = 0x100;
inline constexpr Word MATERIAL_ADDRESS = 0x101;
inline constexpr Word DESIGN_ADDRESS = 0x102;
inline constexpr Word GARMENT_ADDRESS = 0x103;

inline constexpr Word MATERIAL_PRICES_BASE = 0x200;
inline constexpr Word DESIGN_FACTORS_BASE = 0x210;
inline constexpr Word GARMENT_FACTORS_BASE = 0x220;

enum class Material : Word {
    Gold = 0,
    Silver = 1,
    Platinum = 2,
    Steel = 3
};

enum class Design : Word {
    Plain = 0,
    Engraved = 1,
    Gemstones = 2
};

enum class Garment : Word {
    Ring = 0,
    Chain = 1,
    Bracelet = 2
};

struct MaterialOption {
    const char* name;
    Word price_usd_per_gram;
};

struct FactorOption {
    const char* name;
    Word factor;
};

inline constexpr std::array<MaterialOption, 4> MATERIALS{{
    {"Oro", 45},
    {"Plata", 8},
    {"Platino", 90},
    {"Acero", 3}
}};

inline constexpr std::array<FactorOption, 3> DESIGNS{{
    {"Liso", 1},
    {"Grabado", 2},
    {"Pedrería", 3}
}};

inline constexpr std::array<FactorOption, 3> GARMENTS{{
    {"Anillo", 1},
    {"Cadena", 2},
    {"Pulsera", 2}
}};

constexpr std::size_t index(Material material) {
    return static_cast<std::size_t>(material);
}

constexpr std::size_t index(Design design) {
    return static_cast<std::size_t>(design);
}

constexpr std::size_t index(Garment garment) {
    return static_cast<std::size_t>(garment);
}

}
