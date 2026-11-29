#ifndef CRIM_SOURCE_INTERNAL_H_
#define CRIM_SOURCE_INTERNAL_H_

#include <cstddef>
#include <cstdint>
#include <string>

#include <Zydis/Zydis.h>

#include "crim/instruction.h"

namespace crim::detail {

struct RawInstruction {
    ZydisDecodedInstruction instruction;
    ZydisDecodedOperand operands[ZYDIS_MAX_OPERAND_COUNT];
};

ZydisMachineMode ToZydis(MachineMode mode);
bool DecodeRaw(const uint8_t* data, size_t size, MachineMode mode, DecoderFeatures features, RawInstruction& raw);
Instruction Decode(const uint8_t* data, size_t size, uint64_t ip, MachineMode mode,
    DecoderFeatures features = DecoderFeature::ALL);
std::string Format(const Instruction& instruction);

}

#endif
