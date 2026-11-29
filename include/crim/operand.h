#ifndef CRIM_OPERAND_H_
#define CRIM_OPERAND_H_

#include <cstdint>
#include <vector>

#include "crim/register.h"
#include "crim/types.h"

namespace crim {

class Operand {
public:
    struct Data {
        OperandType type = OperandType::UNUSED;
        OperandVisibility visibility = OperandVisibility::INVALID;
        OperandActions actions = 0;
        OperandEncoding encoding = OperandEncoding::NONE;
        MemoryType memory_type = MemoryType::INVALID;
        ElementType element_type = ElementType::INVALID;
        uint16_t element_size = 0;
        uint16_t element_count = 0;
        uint16_t size = 0;
        crim::Register reg = crim::Register::NONE;
        crim::Register segment = crim::Register::NONE;
        crim::Register base = crim::Register::NONE;
        crim::Register index = crim::Register::NONE;
        uint8_t scale = 0;
        bool has_displacement = false;
        bool is_signed = false;
        bool is_relative = false;
        bool has_target = false;
        int64_t displacement = 0;
        uint64_t immediate = 0;
        uint64_t target = 0;
        uint16_t pointer_segment = 0;
        uint32_t pointer_offset = 0;
    };

    Operand() = default;
    explicit Operand(const Data& data) : data_(data) {}

    OperandType Type() const { return data_.type; }
    OperandVisibility Visibility() const { return data_.visibility; }
    OperandActions Actions() const { return data_.actions; }
    OperandEncoding Encoding() const { return data_.encoding; }
    uint16_t Size() const { return data_.size; }
    ElementType GetElementType() const { return data_.element_type; }
    uint16_t ElementSize() const { return data_.element_size; }
    uint16_t ElementCount() const { return data_.element_count; }

    bool IsUnused() const { return data_.type == OperandType::UNUSED; }
    bool IsRegister() const { return data_.type == OperandType::REGISTER; }
    bool IsMemory() const { return data_.type == OperandType::MEMORY; }
    bool IsPointer() const { return data_.type == OperandType::POINTER; }
    bool IsImmediate() const { return data_.type == OperandType::IMMEDIATE; }

    bool IsExplicit() const { return data_.visibility == OperandVisibility::EXPLICIT; }
    bool IsImplicit() const { return data_.visibility == OperandVisibility::IMPLICIT; }
    bool IsHidden() const { return data_.visibility == OperandVisibility::HIDDEN; }
    bool IsVisible() const { return IsExplicit() || IsImplicit(); }

    bool IsWriteMask() const { return data_.encoding == OperandEncoding::MASK; }
    bool IsAddressOnly() const { return IsMemory() && data_.memory_type == MemoryType::AGEN; }
    bool IsVectorIndexed() const { return IsMemory() && data_.memory_type == MemoryType::VSIB; }
    MemoryType GetMemoryType() const { return data_.memory_type; }

    bool IsRead() const { return (data_.actions & OperandAction::MASK_READ) != 0; }
    bool IsWritten() const { return (data_.actions & OperandAction::MASK_WRITE) != 0; }

    crim::Register Register() const { return data_.reg; }
    bool IsRegister(crim::Register reg) const { return IsRegister() && data_.reg == reg; }

    crim::Register Segment() const { return data_.segment; }
    crim::Register Base() const { return data_.base; }
    crim::Register Index() const { return data_.index; }
    uint8_t Scale() const { return data_.scale; }
    bool HasBase() const { return data_.base != crim::Register::NONE; }
    bool HasIndex() const { return data_.index != crim::Register::NONE; }
    bool HasDisplacement() const { return IsMemory() && data_.has_displacement && data_.displacement != 0; }
    int64_t Displacement() const { return data_.displacement; }
    bool IsRipRelative() const {
        return IsMemory() && (data_.base == crim::Register::RIP || data_.base == crim::Register::EIP);
    }
    bool IsAbsolute() const { return IsMemory() && !HasBase() && !HasIndex(); }

    int64_t Immediate() const { return static_cast<int64_t>(data_.immediate); }
    uint64_t ImmediateUnsigned() const { return data_.immediate; }
    bool IsSigned() const { return data_.is_signed; }
    bool IsRelative() const { return IsImmediate() && data_.is_relative; }

    uint16_t PointerSegment() const { return data_.pointer_segment; }
    uint32_t PointerOffset() const { return data_.pointer_offset; }

    bool HasTarget() const { return data_.has_target; }
    uint64_t Target() const { return data_.has_target ? data_.target : 0; }

    bool Uses(crim::Register reg) const;
    std::vector<crim::Register> Registers() const;

    bool operator==(const Operand& other) const;
    bool operator!=(const Operand& other) const { return !(*this == other); }

private:
    Data data_{};
};

}

#endif
