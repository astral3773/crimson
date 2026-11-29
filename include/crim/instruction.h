#ifndef CRIM_INSTRUCTION_H_
#define CRIM_INSTRUCTION_H_

#include <array>
#include <cstdint>
#include <initializer_list>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "crim/category.h"
#include "crim/mnemonic.h"
#include "crim/operand.h"
#include "crim/register.h"
#include "crim/types.h"

namespace crim {

struct AvxInfo {
    uint16_t vector_length = 0;
    MaskMode mask_mode = MaskMode::INVALID;
    Register mask = Register::NONE;
    RoundingMode rounding = RoundingMode::INVALID;
    bool has_zeroing = false;
    bool has_broadcast = false;
    bool has_sae = false;
};

class Instruction {
  public:
    struct Data {
        uint64_t ip = 0;
        uint8_t length = 0;
        crim::Mnemonic mnemonic = crim::Mnemonic::INVALID;
        crim::Category category = crim::Category::INVALID;
        MachineMode mode = MachineMode::LONG_64;
        DecoderFeatures features = DecoderFeature::ALL;
        crim::Encoding encoding = crim::Encoding::LEGACY;
        AvxInfo avx{};
        Attributes attributes = 0;
        uint8_t operand_count = 0;
        uint8_t visible_operand_count = 0;
        uint8_t operand_width = 0;
        uint8_t address_width = 0;
        uint8_t stack_width = 0;
        uint8_t opcode = 0;
        CpuFlags flags_tested = 0;
        CpuFlags flags_modified = 0;
        CpuFlags flags_set_0 = 0;
        CpuFlags flags_set_1 = 0;
        CpuFlags flags_undefined = 0;
        std::array<uint8_t, kMaxInstructionLength> bytes{};
        std::array<crim::Operand, kMaxOperandCount> operands{};
    };

    Instruction() = default;
    explicit Instruction(const Data& data) : data_(data) {
    }

    explicit operator bool() const {
        return IsValid();
    }
    const Instruction* operator->() const {
        return this;
    }
    Instruction* operator->() {
        return this;
    }

    bool IsValid() const {
        return data_.length != 0 && data_.mnemonic != crim::Mnemonic::INVALID;
    }

    uint64_t Ip() const {
        return data_.ip;
    }
    uint64_t NextIp() const {
        return data_.ip + data_.length;
    }
    uint8_t Length() const {
        return data_.length;
    }
    std::span<const uint8_t> Bytes() const {
        return {data_.bytes.data(), data_.length};
    }
    uint8_t Opcode() const {
        return data_.opcode;
    }
    MachineMode Mode() const {
        return data_.mode;
    }
    DecoderFeatures Features() const {
        return data_.features;
    }
    crim::Encoding Encoding() const {
        return data_.encoding;
    }
    bool IsEncoding(crim::Encoding encoding) const {
        return data_.encoding == encoding;
    }
    const AvxInfo& Avx() const {
        return data_.avx;
    }
    uint16_t VectorLength() const {
        return data_.avx.vector_length;
    }
    Register MaskRegister() const {
        return data_.avx.mask;
    }
    bool HasWriteMask() const {
        return data_.avx.mask != Register::NONE && data_.avx.mask != Register::K0;
    }
    bool HasZeroingMask() const {
        return data_.avx.has_zeroing;
    }
    bool HasBroadcast() const {
        return data_.avx.has_broadcast;
    }
    RoundingMode Rounding() const {
        return data_.avx.rounding;
    }
    bool HasSae() const {
        return data_.avx.has_sae;
    }
    uint8_t OperandWidth() const {
        return data_.operand_width;
    }
    uint8_t AddressWidth() const {
        return data_.address_width;
    }
    uint8_t StackWidth() const {
        return data_.stack_width;
    }
    bool Contains(uint64_t address) const {
        return address >= Ip() && address < NextIp();
    }

    crim::Mnemonic Mnemonic() const {
        return data_.mnemonic;
    }
    bool IsMnemonic(crim::Mnemonic mnemonic) const {
        return data_.mnemonic == mnemonic;
    }
    bool IsMnemonic(std::initializer_list<crim::Mnemonic> mnemonics) const;

    crim::Category Category() const {
        return data_.category;
    }
    bool IsCategory(crim::Category category) const {
        return data_.category == category;
    }

    Attributes GetAttributes() const {
        return data_.attributes;
    }
    bool HasAttribute(Attributes attribute) const {
        return (data_.attributes & attribute) != 0;
    }

    size_t OperandCount() const {
        return data_.operand_count;
    }
    size_t VisibleOperandCount() const {
        return data_.visible_operand_count;
    }
    std::span<const crim::Operand> Operands() const {
        return {data_.operands.data(), data_.operand_count};
    }
    std::span<const crim::Operand> VisibleOperands() const {
        return {data_.operands.data(), data_.visible_operand_count};
    }
    const crim::Operand& Operand(size_t index) const;

    const crim::Operand* FirstOperand(OperandType type) const;
    const crim::Operand* MemoryOperand() const {
        return FirstOperand(OperandType::MEMORY);
    }
    const crim::Operand* ImmediateOperand() const {
        return FirstOperand(OperandType::IMMEDIATE);
    }
    const crim::Operand* RegisterOperand() const {
        return FirstOperand(OperandType::REGISTER);
    }

    bool HasMemoryOperand() const {
        return MemoryOperand() != nullptr;
    }
    bool HasImmediate() const {
        return ImmediateOperand() != nullptr;
    }
    int64_t Immediate() const;
    uint64_t ImmediateUnsigned() const;
    std::optional<int64_t> TryImmediate() const;

    bool HasDisplacement(size_t index = kNoOperand) const;
    int64_t Displacement(size_t index = kNoOperand) const;

    uint64_t MemoryTarget(size_t index = kNoOperand) const;
    uint64_t BranchTarget() const;

    bool IsCall() const {
        return data_.category == crim::Category::CALL;
    }
    bool IsRet() const {
        return data_.category == crim::Category::RET;
    }
    bool IsJmp() const {
        return data_.mnemonic == crim::Mnemonic::JMP;
    }
    bool IsCondBranch() const {
        return data_.category == crim::Category::COND_BR;
    }
    bool IsUncondBranch() const {
        return data_.category == crim::Category::UNCOND_BR;
    }
    bool IsBranch() const {
        return IsCondBranch() || IsUncondBranch();
    }
    bool IsRelative() const {
        return HasAttribute(Attribute::IS_RELATIVE);
    }
    bool IsRelativeBranch() const;
    bool IsIndirectBranch() const;
    bool IsControlFlow() const;
    bool IsSyscall() const {
        return data_.category == crim::Category::SYSCALL;
    }
    bool IsSysret() const {
        return data_.category == crim::Category::SYSRET;
    }
    bool IsInterrupt() const {
        return data_.category == crim::Category::INTERRUPT;
    }
    bool IsNop() const;
    bool IsInt3() const {
        return data_.mnemonic == crim::Mnemonic::INT3;
    }
    bool IsPadding() const {
        return IsInt3() || IsNop();
    }
    bool IsPush() const {
        return data_.mnemonic == crim::Mnemonic::PUSH;
    }
    bool IsPop() const {
        return data_.mnemonic == crim::Mnemonic::POP;
    }
    bool IsMov() const {
        return data_.mnemonic == crim::Mnemonic::MOV;
    }
    bool IsLea() const {
        return data_.mnemonic == crim::Mnemonic::LEA;
    }
    bool IsStackAllocation() const;
    bool IsStackDeallocation() const;
    bool IsRipRelative() const;
    bool IsPrivileged() const {
        return HasAttribute(Attribute::IS_PRIVILEGED);
    }

    bool HasLock() const {
        return HasAttribute(Attribute::HAS_LOCK);
    }
    bool HasRep() const {
        return HasAttribute(Attribute::HAS_REP | Attribute::HAS_REPE | Attribute::HAS_REPNE);
    }
    bool HasSegmentOverride() const {
        return HasAttribute(Attribute::HAS_SEGMENT);
    }
    bool HasRex() const {
        return HasAttribute(Attribute::HAS_REX);
    }
    bool HasVex() const {
        return HasAttribute(Attribute::HAS_VEX);
    }
    bool HasEvex() const {
        return HasAttribute(Attribute::HAS_EVEX);
    }
    bool HasModrm() const {
        return HasAttribute(Attribute::HAS_MODRM);
    }
    bool HasSib() const {
        return HasAttribute(Attribute::HAS_SIB);
    }

    CpuFlags TestedFlags() const {
        return data_.flags_tested;
    }
    CpuFlags ModifiedFlags() const {
        return data_.flags_modified;
    }
    CpuFlags ClearedFlags() const {
        return data_.flags_set_0;
    }
    CpuFlags SetFlags() const {
        return data_.flags_set_1;
    }
    CpuFlags UndefinedFlags() const {
        return data_.flags_undefined;
    }
    bool TestsFlag(CpuFlags flags) const {
        return (data_.flags_tested & flags) != 0;
    }
    bool ModifiesFlag(CpuFlags flags) const {
        return ((data_.flags_modified | data_.flags_set_0 | data_.flags_set_1 | data_.flags_undefined) & flags) != 0;
    }
    std::optional<CpuFlags> BranchConditionFlags() const;

    std::vector<crim::Register> Registers(bool include_memory = false) const;
    std::vector<crim::Register> ReadRegisters() const;
    std::vector<crim::Register> WrittenRegisters() const;
    bool Uses(crim::Register reg) const;
    bool Reads(crim::Register reg) const;
    bool Writes(crim::Register reg) const;

    std::string ToString() const;

  private:
    Data data_{};
};

Instruction Decode(uint64_t address, MachineMode mode = MachineMode::LONG_64);
Instruction Decode(std::span<const uint8_t> bytes, uint64_t ip = 0, MachineMode mode = MachineMode::LONG_64,
                   DecoderFeatures features = DecoderFeature::ALL);

struct References {
    uint8_t length = 0;
    crim::Mnemonic mnemonic = crim::Mnemonic::INVALID;
    std::array<uint64_t, 2> targets{};
    explicit operator bool() const {
        return length != 0;
    }
    uint8_t Length() const {
        return length;
    }
};

bool Decode(std::span<const uint8_t> bytes, uint64_t ip, References& result, MachineMode mode = MachineMode::LONG_64,
            DecoderFeatures features = DecoderFeature::ALL);

size_t Decode(std::span<const uint8_t> bytes, uint64_t ip,
              const std::function<bool(uint64_t, const References&)>& callback, size_t limit = SIZE_MAX,
              MachineMode mode = MachineMode::LONG_64, DecoderFeatures features = DecoderFeature::ALL);

uint64_t CalcBranchTarget(uint64_t address, Mnemonic mnemonic);
uint64_t CalcBranchTarget(const Instruction& instruction, Mnemonic mnemonic);

}

#endif
