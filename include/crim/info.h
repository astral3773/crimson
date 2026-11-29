#ifndef CRIM_INFO_H_
#define CRIM_INFO_H_

#include <array>
#include <cstdint>
#include <string_view>
#include <vector>

#include "crim/category.h"
#include "crim/mnemonic.h"
#include "crim/register.h"
#include "crim/types.h"

namespace crim {

std::string_view ToString(Mnemonic mnemonic);
std::string_view ToString(Register reg);
std::string_view ToString(Category category);

RegClass ClassOf(Register reg);
uint16_t WidthOf(Register reg, MachineMode mode = MachineMode::LONG_64);
int8_t IdOf(Register reg);
Register LargestEnclosing(Register reg, MachineMode mode = MachineMode::LONG_64);
Register EncodeRegister(RegClass register_class, uint8_t id);
bool IsSameRegister(Register first, Register second, MachineMode mode = MachineMode::LONG_64);

inline bool IsGpr8(Register reg) { return ClassOf(reg) == RegClass::GPR8; }
inline bool IsGpr16(Register reg) { return ClassOf(reg) == RegClass::GPR16; }
inline bool IsGpr32(Register reg) { return ClassOf(reg) == RegClass::GPR32; }
inline bool IsGpr64(Register reg) { return ClassOf(reg) == RegClass::GPR64; }
inline bool IsGpr(Register reg) { return IsGpr8(reg) || IsGpr16(reg) || IsGpr32(reg) || IsGpr64(reg); }
inline bool IsX87(Register reg) { return ClassOf(reg) == RegClass::X87; }
inline bool IsMmx(Register reg) { return ClassOf(reg) == RegClass::MMX; }
inline bool IsXmm(Register reg) { return ClassOf(reg) == RegClass::XMM; }
inline bool IsYmm(Register reg) { return ClassOf(reg) == RegClass::YMM; }
inline bool IsZmm(Register reg) { return ClassOf(reg) == RegClass::ZMM; }
inline bool IsVector(Register reg) { return IsXmm(reg) || IsYmm(reg) || IsZmm(reg); }
inline bool IsMask(Register reg) { return ClassOf(reg) == RegClass::MASK; }
inline bool IsSegment(Register reg) { return ClassOf(reg) == RegClass::SEGMENT; }
inline bool IsFlags(Register reg) { return ClassOf(reg) == RegClass::FLAGS; }
inline bool IsInstructionPointer(Register reg) { return ClassOf(reg) == RegClass::IP; }
inline bool IsControl(Register reg) { return ClassOf(reg) == RegClass::CONTROL; }
inline bool IsDebug(Register reg) { return ClassOf(reg) == RegClass::DEBUG; }

template <typename... T>
std::vector<Mnemonic> AllMnemonicsExcept(T... excluded) {
    constexpr size_t kCount = static_cast<size_t>(Mnemonic::MAX_VALUE) + 1;
    std::array<bool, kCount> skip{};
    ((skip[static_cast<size_t>(excluded)] = true), ...);

    std::vector<Mnemonic> result;
    result.reserve(kCount);
    for (size_t i = 1; i < kCount; ++i) {
        if (!skip[i]) {
            result.push_back(static_cast<Mnemonic>(i));
        }
    }

    return result;
}

}

#endif
