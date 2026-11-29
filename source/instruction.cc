#include "crim/instruction.h"

#include <algorithm>
#include <cstring>

#include "crim/info.h"
#include "internal.h"

namespace crim {

static_assert(static_cast<int>(Mnemonic::MAX_VALUE) == ZYDIS_MNEMONIC_MAX_VALUE);
static_assert(static_cast<int>(Mnemonic::MOVAPS) == ZYDIS_MNEMONIC_MOVAPS);
static_assert(static_cast<int>(Mnemonic::JMP) == ZYDIS_MNEMONIC_JMP);
static_assert(static_cast<int>(Register::MAX_VALUE) == ZYDIS_REGISTER_MAX_VALUE);
static_assert(static_cast<int>(Register::RAX) == ZYDIS_REGISTER_RAX);
static_assert(static_cast<int>(Register::GS) == ZYDIS_REGISTER_GS);
static_assert(static_cast<int>(Category::MAX_VALUE) == ZYDIS_CATEGORY_MAX_VALUE);
static_assert(static_cast<int>(Category::COND_BR) == ZYDIS_CATEGORY_COND_BR);
static_assert(static_cast<int>(OperandType::IMMEDIATE) == ZYDIS_OPERAND_TYPE_IMMEDIATE);
static_assert(static_cast<int>(OperandVisibility::HIDDEN) == ZYDIS_OPERAND_VISIBILITY_HIDDEN);
static_assert(static_cast<int>(RegClass::BOUND) == ZYDIS_REGCLASS_BOUND);
static_assert(OperandAction::CONDWRITE == ZYDIS_OPERAND_ACTION_CONDWRITE);
static_assert(CpuFlag::OF == ZYDIS_CPUFLAG_OF);
static_assert(CpuFlag::ID == ZYDIS_CPUFLAG_ID);
static_assert(Attribute::IS_RELATIVE == ZYDIS_ATTRIB_IS_RELATIVE);
static_assert(Attribute::HAS_EVEX_B == ZYDIS_ATTRIB_HAS_EVEX_B);
static_assert(static_cast<int>(OperandEncoding::MASK) == ZYDIS_OPERAND_ENCODING_MASK);
static_assert(static_cast<int>(OperandEncoding::JIMM16_32_32) == ZYDIS_OPERAND_ENCODING_MAX_VALUE);
static_assert(static_cast<int>(MemoryType::VSIB) == ZYDIS_MEMOP_TYPE_VSIB);
static_assert(static_cast<int>(ElementType::CC) == ZYDIS_ELEMENT_TYPE_CC);
static_assert(static_cast<int>(Encoding::MVEX) == ZYDIS_INSTRUCTION_ENCODING_MVEX);
static_assert(static_cast<int>(MaskMode::CONTROL_ZEROING) == ZYDIS_MASK_MODE_CONTROL_ZEROING);
static_assert(static_cast<int>(RoundingMode::RZ) == ZYDIS_ROUNDING_MODE_RZ);
static_assert(kMaxOperandCount == ZYDIS_MAX_OPERAND_COUNT);
static_assert(kMaxInstructionLength == ZYDIS_MAX_INSTRUCTION_LENGTH);

namespace detail {

ZydisMachineMode ToZydis(MachineMode mode) {
    switch (mode) {
    case MachineMode::LONG_COMPAT_32:
        return ZYDIS_MACHINE_MODE_LONG_COMPAT_32;
    case MachineMode::LEGACY_32:
        return ZYDIS_MACHINE_MODE_LEGACY_32;
    default:
        return ZYDIS_MACHINE_MODE_LONG_64;
    }
}

static ZydisDecoder MakeDecoder(MachineMode mode, DecoderFeatures features) {
    ZydisDecoder decoder{ToZydis(mode), mode == MachineMode::LONG_64 ? ZYDIS_STACK_WIDTH_64 : ZYDIS_STACK_WIDTH_32,
                         (1u << ZYDIS_DECODER_MODE_MPX) | (1u << ZYDIS_DECODER_MODE_CET) |
                             (1u << ZYDIS_DECODER_MODE_LZCNT) | (1u << ZYDIS_DECODER_MODE_TZCNT) |
                             (1u << ZYDIS_DECODER_MODE_CLDEMOTE) | (1u << ZYDIS_DECODER_MODE_IPREFETCH)};

    static constexpr struct {
        DecoderFeatures feature;
        ZydisDecoderMode mode;
    } kFeatureModes[] = {
        {DecoderFeature::MPX, ZYDIS_DECODER_MODE_MPX},
        {DecoderFeature::CET, ZYDIS_DECODER_MODE_CET},
        {DecoderFeature::LZCNT, ZYDIS_DECODER_MODE_LZCNT},
        {DecoderFeature::TZCNT, ZYDIS_DECODER_MODE_TZCNT},
        {DecoderFeature::WBNOINVD, ZYDIS_DECODER_MODE_WBNOINVD},
        {DecoderFeature::CLDEMOTE, ZYDIS_DECODER_MODE_CLDEMOTE},
        {DecoderFeature::IPREFETCH, ZYDIS_DECODER_MODE_IPREFETCH},
    };
    if (features != DecoderFeature::ALL)
        for (const auto& entry : kFeatureModes) {
            if (features & entry.feature) {
                continue;
            }

            decoder.decoder_mode &= ~(1u << entry.mode);
        }

    return decoder;
}

bool DecodeRaw(const uint8_t* data, size_t size, MachineMode mode, DecoderFeatures features, RawInstruction& raw) {
    if (!data || !size) {
        return false;
    }

    const ZydisDecoder decoder = MakeDecoder(mode, features);

    return ZYAN_SUCCESS(ZydisDecoderDecodeFull(&decoder, data, size, &raw.instruction, raw.operands));
}

bool HasDisplacementOnlySib(const ZydisDecodedInstruction& instruction) {
    return (instruction.attributes & ZYDIS_ATTRIB_HAS_SIB) != 0 && instruction.raw.modrm.mod == 0 &&
           instruction.raw.sib.base == 5;
}

Instruction Decode(const uint8_t* data, size_t size, uint64_t ip, MachineMode mode, DecoderFeatures features) {
    RawInstruction raw;
    if (!DecodeRaw(data, (std::min)(size, kMaxInstructionLength), mode, features, raw)) {
        return Instruction{};
    }

    const ZydisDecodedInstruction& source = raw.instruction;

    Instruction::Data data_out{};
    data_out.ip = ip;
    data_out.length = source.length;
    data_out.mnemonic = static_cast<Mnemonic>(source.mnemonic);
    data_out.category = static_cast<Category>(source.meta.category);
    data_out.mode = mode;
    data_out.features = features;
    data_out.encoding = static_cast<Encoding>(source.encoding);
    data_out.avx.vector_length = source.avx.vector_length;
    data_out.avx.mask_mode = static_cast<MaskMode>(source.avx.mask.mode);
    data_out.avx.mask = static_cast<Register>(source.avx.mask.reg);
    data_out.avx.rounding = static_cast<RoundingMode>(source.avx.rounding.mode);
    data_out.avx.has_zeroing = source.encoding == ZYDIS_INSTRUCTION_ENCODING_EVEX && source.raw.evex.z != 0;
    data_out.avx.has_broadcast =
        source.avx.broadcast.mode != ZYDIS_BROADCAST_MODE_INVALID && !source.avx.broadcast.is_static;
    data_out.avx.has_sae = source.avx.has_sae != 0;
    data_out.attributes = source.attributes;
    data_out.operand_count = source.operand_count;
    data_out.visible_operand_count = source.operand_count_visible;
    data_out.operand_width = source.operand_width;
    data_out.address_width = source.address_width;
    data_out.stack_width = source.stack_width;
    data_out.opcode = source.opcode;

    if (source.cpu_flags) {
        data_out.flags_tested = source.cpu_flags->tested;
        data_out.flags_modified = source.cpu_flags->modified;
        data_out.flags_set_0 = source.cpu_flags->set_0;
        data_out.flags_set_1 = source.cpu_flags->set_1;
        data_out.flags_undefined = source.cpu_flags->undefined;
    }

    std::memcpy(data_out.bytes.data(), data, source.length);

    for (size_t i = 0; i < source.operand_count; ++i) {
        const ZydisDecodedOperand& operand = raw.operands[i];

        Operand::Data out{};
        out.type = static_cast<OperandType>(operand.type);
        out.visibility = static_cast<OperandVisibility>(operand.visibility);
        out.actions = static_cast<OperandActions>(operand.actions);
        out.encoding = static_cast<OperandEncoding>(operand.encoding);
        out.element_type = static_cast<ElementType>(operand.element_type);
        out.element_size = operand.element_size;
        out.element_count = operand.element_count;
        out.size = operand.size;

        switch (operand.type) {
        case ZYDIS_OPERAND_TYPE_REGISTER:
            out.reg = static_cast<Register>(operand.reg.value);
            break;
        case ZYDIS_OPERAND_TYPE_MEMORY:
            out.memory_type = static_cast<MemoryType>(operand.mem.type);
            out.segment = static_cast<Register>(operand.mem.segment);
            out.base = static_cast<Register>(operand.mem.base);
            out.index = static_cast<Register>(operand.mem.index);
            out.scale = operand.mem.scale;
            out.has_displacement = operand.mem.disp.has_displacement != 0;
            out.displacement = operand.mem.disp.value;
            if (operand.mem.base == ZYDIS_REGISTER_R13D && HasDisplacementOnlySib(source)) {
                out.base = Register::NONE;
                out.has_displacement = true;
                out.displacement = source.raw.disp.value;
            }
            break;
        case ZYDIS_OPERAND_TYPE_POINTER:
            out.pointer_segment = operand.ptr.segment;
            out.pointer_offset = operand.ptr.offset;
            break;
        case ZYDIS_OPERAND_TYPE_IMMEDIATE:
            out.is_signed = operand.imm.is_signed != 0;
            out.is_relative = operand.imm.is_relative != 0;
            out.immediate = operand.imm.value.u;
            break;
        default:
            break;
        }

        const bool can_resolve = operand.type == ZYDIS_OPERAND_TYPE_MEMORY ||
                                 (operand.type == ZYDIS_OPERAND_TYPE_IMMEDIATE && operand.imm.is_relative);
        if (can_resolve) {
            ZyanU64 target = 0;
            if (ZYAN_SUCCESS(ZydisCalcAbsoluteAddress(&source, &operand, ip, &target))) {
                out.has_target = true;
                out.target = target;
            }
        }

        data_out.operands[i] = Operand(out);
    }

    return Instruction(data_out);
}

std::string Format(const Instruction& instruction) {
    if (!instruction) {
        return {};
    }

    RawInstruction raw;
    const auto bytes = instruction.Bytes();
    if (!DecodeRaw(bytes.data(), bytes.size(), instruction.Mode(), instruction.Features(), raw)) {
        return {};
    }

    ZydisFormatter formatter;
    if (!ZYAN_SUCCESS(ZydisFormatterInit(&formatter, ZYDIS_FORMATTER_STYLE_INTEL))) {
        return {};
    }

    char buffer[256];
    if (!ZYAN_SUCCESS(ZydisFormatterFormatInstruction(&formatter, &raw.instruction, raw.operands,
                                                      raw.instruction.operand_count_visible, buffer, sizeof(buffer),
                                                      instruction.Ip(), ZYAN_NULL))) {
        return {};
    }

    return buffer;
}

}

std::string_view ToString(Mnemonic mnemonic) {
    const char* result = ZydisMnemonicGetString(static_cast<ZydisMnemonic>(mnemonic));
    return result ? result : "";
}

std::string_view ToString(Register reg) {
    const char* result = ZydisRegisterGetString(static_cast<ZydisRegister>(reg));
    return result ? result : "";
}

std::string_view ToString(Category category) {
    const char* result = ZydisCategoryGetString(static_cast<ZydisInstructionCategory>(category));
    return result ? result : "";
}

RegClass ClassOf(Register reg) {
    return static_cast<RegClass>(ZydisRegisterGetClass(static_cast<ZydisRegister>(reg)));
}

uint16_t WidthOf(Register reg, MachineMode mode) {
    return ZydisRegisterGetWidth(detail::ToZydis(mode), static_cast<ZydisRegister>(reg));
}

int8_t IdOf(Register reg) {
    return ZydisRegisterGetId(static_cast<ZydisRegister>(reg));
}

Register LargestEnclosing(Register reg, MachineMode mode) {
    const ZydisRegister result =
        ZydisRegisterGetLargestEnclosing(detail::ToZydis(mode), static_cast<ZydisRegister>(reg));
    return result == ZYDIS_REGISTER_NONE ? reg : static_cast<Register>(result);
}

Register EncodeRegister(RegClass register_class, uint8_t id) {
    return static_cast<Register>(ZydisRegisterEncode(static_cast<ZydisRegisterClass>(register_class), id));
}

bool IsSameRegister(Register first, Register second, MachineMode mode) {
    if (first == Register::NONE || second == Register::NONE) {
        return false;
    }

    return LargestEnclosing(first, mode) == LargestEnclosing(second, mode);
}

bool Operand::Uses(crim::Register reg) const {
    if (reg == crim::Register::NONE) {
        return false;
    }

    if (IsRegister()) {
        return data_.reg == reg;
    }

    if (IsMemory()) {
        return data_.base == reg || data_.index == reg || data_.segment == reg;
    }

    return false;
}

std::vector<crim::Register> Operand::Registers() const {
    std::vector<crim::Register> result;

    if (IsRegister()) {
        result.push_back(data_.reg);
    } else if (IsMemory()) {
        for (const crim::Register reg : {data_.base, data_.index, data_.segment}) {
            if (reg != crim::Register::NONE) {
                result.push_back(reg);
            }
        }
    }

    return result;
}

bool Operand::operator==(const Operand& other) const {
    if (data_.type != other.data_.type) {
        return false;
    }

    switch (data_.type) {
    case OperandType::REGISTER:
        return data_.reg == other.data_.reg;
    case OperandType::MEMORY:
        return data_.segment == other.data_.segment && data_.base == other.data_.base &&
               data_.index == other.data_.index && data_.scale == other.data_.scale &&
               data_.has_displacement == other.data_.has_displacement && data_.displacement == other.data_.displacement;
    case OperandType::POINTER:
        return data_.pointer_segment == other.data_.pointer_segment &&
               data_.pointer_offset == other.data_.pointer_offset;
    case OperandType::IMMEDIATE:
        return data_.immediate == other.data_.immediate;
    default:
        return false;
    }
}

bool Instruction::IsMnemonic(std::initializer_list<crim::Mnemonic> mnemonics) const {
    return std::find(mnemonics.begin(), mnemonics.end(), data_.mnemonic) != mnemonics.end();
}

const crim::Operand& Instruction::Operand(size_t index) const {
    static const crim::Operand kEmpty{};
    if (index >= data_.operand_count) {
        return kEmpty;
    }

    return data_.operands[index];
}

const crim::Operand* Instruction::FirstOperand(OperandType type) const {
    for (const crim::Operand& operand : Operands()) {
        if (operand.Type() == type) {
            return &operand;
        }
    }

    return nullptr;
}

int64_t Instruction::Immediate() const {
    const crim::Operand* operand = ImmediateOperand();
    return operand ? operand->Immediate() : 0;
}

uint64_t Instruction::ImmediateUnsigned() const {
    const crim::Operand* operand = ImmediateOperand();
    return operand ? operand->ImmediateUnsigned() : 0;
}

std::optional<int64_t> Instruction::TryImmediate() const {
    const crim::Operand* operand = ImmediateOperand();
    if (!operand) {
        return std::nullopt;
    }

    return operand->Immediate();
}

bool Instruction::HasDisplacement(size_t index) const {
    if (index != kNoOperand) {
        return Operand(index).HasDisplacement();
    }

    const crim::Operand* operand = MemoryOperand();
    return operand && operand->HasDisplacement();
}

int64_t Instruction::Displacement(size_t index) const {
    if (index != kNoOperand) {
        return Operand(index).Displacement();
    }

    const crim::Operand* operand = MemoryOperand();
    return operand ? operand->Displacement() : 0;
}

uint64_t Instruction::MemoryTarget(size_t index) const {
    if (index != kNoOperand) {
        return Operand(index).Target();
    }

    for (const crim::Operand& operand : Operands()) {
        if (operand.HasTarget()) {
            return operand.Target();
        }
    }

    return 0;
}

uint64_t Instruction::BranchTarget() const {
    if (!IsBranch() && !IsCall()) {
        return 0;
    }

    for (const crim::Operand& operand : Operands()) {
        if (operand.IsRelative() && operand.HasTarget()) {
            return operand.Target();
        }
    }

    return 0;
}

bool Instruction::IsRelativeBranch() const {
    return BranchTarget() != 0;
}

bool Instruction::IsIndirectBranch() const {
    return (IsBranch() || IsCall()) && !IsRelativeBranch();
}

bool Instruction::IsControlFlow() const {
    switch (data_.category) {
    case crim::Category::CALL:
    case crim::Category::RET:
    case crim::Category::UNCOND_BR:
    case crim::Category::COND_BR:
    case crim::Category::SYSCALL:
    case crim::Category::SYSRET:
    case crim::Category::INTERRUPT:
        return true;
    default:
        return false;
    }
}

bool Instruction::IsNop() const {
    return data_.mnemonic == crim::Mnemonic::NOP || data_.category == crim::Category::NOP ||
           data_.category == crim::Category::WIDENOP;
}

bool Instruction::IsStackAllocation() const {
    return data_.mnemonic == crim::Mnemonic::SUB &&
           (Operand(0).IsRegister(crim::Register::RSP) || Operand(0).IsRegister(crim::Register::ESP));
}

bool Instruction::IsStackDeallocation() const {
    return data_.mnemonic == crim::Mnemonic::ADD &&
           (Operand(0).IsRegister(crim::Register::RSP) || Operand(0).IsRegister(crim::Register::ESP));
}

bool Instruction::IsRipRelative() const {
    for (const crim::Operand& operand : Operands()) {
        if (operand.IsRipRelative()) {
            return true;
        }
    }

    return false;
}

std::optional<CpuFlags> Instruction::BranchConditionFlags() const {
    if (!IsCondBranch()) {
        return std::nullopt;
    }

    return data_.flags_tested;
}

static void PushUnique(std::vector<Register>& registers, Register reg) {
    if (reg == Register::NONE) {
        return;
    }

    if (std::find(registers.begin(), registers.end(), reg) == registers.end()) {
        registers.push_back(reg);
    }
}

std::vector<crim::Register> Instruction::Registers(bool include_memory) const {
    std::vector<crim::Register> result;

    for (const crim::Operand& operand : VisibleOperands()) {
        if (operand.IsRegister()) {
            result.push_back(operand.Register());
        } else if (include_memory && operand.IsMemory()) {
            for (const crim::Register reg : operand.Registers()) {
                result.push_back(reg);
            }
        }
    }

    return result;
}

std::vector<crim::Register> Instruction::ReadRegisters() const {
    std::vector<crim::Register> result;

    for (const crim::Operand& operand : Operands()) {
        if (operand.IsRegister() && operand.IsRead()) {
            PushUnique(result, operand.Register());
        } else if (operand.IsMemory()) {
            PushUnique(result, operand.Base());
            PushUnique(result, operand.Index());
        }
    }

    return result;
}

std::vector<crim::Register> Instruction::WrittenRegisters() const {
    std::vector<crim::Register> result;

    for (const crim::Operand& operand : Operands()) {
        if (operand.IsRegister() && operand.IsWritten()) {
            PushUnique(result, operand.Register());
        }
    }

    return result;
}

bool Instruction::Uses(crim::Register reg) const {
    for (const crim::Operand& operand : Operands()) {
        if (operand.Uses(reg)) {
            return true;
        }
    }

    return false;
}

bool Instruction::Reads(crim::Register reg) const {
    for (const crim::Register candidate : ReadRegisters()) {
        if (IsSameRegister(candidate, reg, data_.mode)) {
            return true;
        }
    }

    return false;
}

bool Instruction::Writes(crim::Register reg) const {
    for (const crim::Register candidate : WrittenRegisters()) {
        if (IsSameRegister(candidate, reg, data_.mode)) {
            return true;
        }
    }

    return false;
}

std::string Instruction::ToString() const {
    return detail::Format(*this);
}

Instruction Decode(uint64_t address, MachineMode mode) {
    return detail::Decode(reinterpret_cast<const uint8_t*>(address), kMaxInstructionLength, address, mode);
}

Instruction Decode(std::span<const uint8_t> bytes, uint64_t ip, MachineMode mode, DecoderFeatures features) {
    return detail::Decode(bytes.data(), bytes.size(), ip, mode, features);
}

static bool DecodeReferences(const ZydisDecoder& decoder, const ZydisDecoder& minimal, std::span<const uint8_t> bytes,
                             uint64_t ip, References& result) {
    result = {};
    if (bytes.empty())
        return false;
    ZydisDecoderContext context;
    ZydisDecodedInstruction instruction;
    if (!ZYAN_SUCCESS(ZydisDecoderDecodeInstruction(&minimal, &context, bytes.data(), bytes.size(), &instruction))) {
        return false;
    }
    result.length = instruction.length;
    result.mnemonic = static_cast<Mnemonic>(instruction.mnemonic);
    if (!(instruction.attributes & ZYDIS_ATTRIB_IS_RELATIVE) && !instruction.raw.disp.size)
        return true;
    if (instruction.encoding != ZYDIS_INSTRUCTION_ENCODING_LEGACY &&
        !ZYAN_SUCCESS(ZydisDecoderDecodeInstruction(&decoder, &context, bytes.data(), bytes.size(), &instruction))) {
        result = {};
        return false;
    }
    const uint8_t count = (std::min)(instruction.operand_count_visible, uint8_t{2});
    ZydisDecodedOperand operands[2];
    if (!ZYAN_SUCCESS(ZydisDecoderDecodeOperands(&decoder, &context, &instruction, operands, count))) {
        result = {};
        return false;
    }
    for (uint8_t i = 0; i < count; ++i) {
        const auto& operand = operands[i];
        if (operand.type != ZYDIS_OPERAND_TYPE_MEMORY &&
            !(operand.type == ZYDIS_OPERAND_TYPE_IMMEDIATE && operand.imm.is_relative))
            continue;
        ZyanU64 target = 0;
        if (ZYAN_SUCCESS(ZydisCalcAbsoluteAddress(&instruction, &operand, ip, &target)))
            result.targets[i] = target;
    }
    return true;
}

bool Decode(std::span<const uint8_t> bytes, uint64_t ip, References& result, MachineMode mode,
            DecoderFeatures features) {
    const auto decoder = detail::MakeDecoder(mode, features);
    auto minimal = decoder;
    minimal.decoder_mode |= 1u << ZYDIS_DECODER_MODE_MINIMAL;
    return DecodeReferences(decoder, minimal, bytes, ip, result);
}

size_t Decode(std::span<const uint8_t> bytes, uint64_t ip,
              const std::function<bool(uint64_t, const References&)>& callback, size_t limit, MachineMode mode,
              DecoderFeatures features) {
    const auto decoder = detail::MakeDecoder(mode, features);
    auto minimal = decoder;
    minimal.decoder_mode |= 1u << ZYDIS_DECODER_MODE_MINIMAL;
    size_t offset = 0;
    while (offset < bytes.size() && offset < limit) {
        References references;
        const uint64_t address = ip + offset;
        if (!DecodeReferences(decoder, minimal, bytes.subspan(offset), address, references)) {
            ++offset;
            continue;
        }
        offset += references.length;
        if ((references.targets[0] || references.targets[1]) && !callback(address, references))
            break;
    }
    return offset;
}

uint64_t CalcBranchTarget(const Instruction& instruction, Mnemonic mnemonic) {
    if (!instruction) {
        return 0;
    }

    if (instruction.IsMnemonic(mnemonic)) {
        return instruction.MemoryTarget(0);
    }

    return instruction.NextIp();
}

uint64_t CalcBranchTarget(uint64_t address, Mnemonic mnemonic) {
    return CalcBranchTarget(Decode(address), mnemonic);
}

}
