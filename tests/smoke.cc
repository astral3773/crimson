#include <Windows.h>

#include <crimson.h>

#include <cstdio>
#include <cstdlib>
#include <vector>

using crim::Mnemonic;
using crim::Register;

static int failures = 0;

#define CHECK(expression)                                                                                              \
    do {                                                                                                               \
        if (!(expression)) {                                                                                           \
            ++failures;                                                                                                \
            std::printf("FAILED line %d: %s\n", __LINE__, #expression);                                                \
        }                                                                                                              \
    } while (false)

static const std::vector<uint8_t> kCode = {
    0x40, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0x05, 0x10, 0x00, 0x00, 0x00, 0xB8, 0x37, 0x13, 0x00, 0x00,
    0x85, 0xC0, 0x74, 0x05, 0xE8, 0x00, 0x01, 0x00, 0x00, 0x65, 0x48, 0x8B, 0x04, 0x25, 0x30, 0x00, 0x00, 0x00,
    0x0F, 0x28, 0xC1, 0x48, 0x8D, 0x0D, 0x00, 0x02, 0x00, 0x00, 0x48, 0x83, 0xC4, 0x20, 0x5B, 0xC3, 0xCC, 0xCC,
};

static constexpr uint64_t kBase = 0x140001000;

static void TestSingle() {
    crim::Instruction instr = crim::Decode(std::span(kCode).subspan(6), kBase + 6);
    CHECK(instr);
    CHECK(instr->Mnemonic() == Mnemonic::MOV);
    CHECK(instr->IsMnemonic(Mnemonic::MOV));
    CHECK(instr->IsMnemonic({Mnemonic::LEA, Mnemonic::MOV}));
    CHECK(instr->Length() == 7);
    CHECK(instr->MemoryTarget() == kBase + 6 + 7 + 0x10);
    CHECK(instr->MemoryTarget(1) == kBase + 6 + 7 + 0x10);
    CHECK(instr->IsRipRelative());
    CHECK(instr->Operand(0).IsRegister(Register::RAX));
    CHECK(instr->Operand(1).IsMemory());
    CHECK(instr->Operand(1).Base() == Register::RIP);
    CHECK(instr->Operand(9).IsUnused());
    CHECK(instr->VisibleOperandCount() == 2);
    CHECK(instr->Writes(Register::EAX));
    CHECK(!instr->IsCondBranch());
    CHECK(instr->ToString() == "mov rax, [0x000000014000101D]");

    size_t visible = 0;
    for (auto& op : instr->VisibleOperands()) {
        visible += op.IsVisible() ? 1 : 0;
    }
    CHECK(visible == 2);

    crim::Instruction invalid = crim::Decode(std::span<const uint8_t>{}, 0);
    CHECK(!invalid);
    CHECK(invalid->Mnemonic() == Mnemonic::INVALID);
}

static std::vector<crim::Instruction> DecodeAll(std::span<const uint8_t> bytes, uint64_t ip, size_t count = SIZE_MAX) {
    std::vector<crim::Instruction> result;
    while (!bytes.empty() && result.size() < count) {
        auto instruction = crim::Decode(bytes, ip);
        if (!instruction)
            break;
        bytes = bytes.subspan(instruction.Length());
        ip = instruction.NextIp();
        result.push_back(instruction);
    }
    return result;
}

static void TestDecode() {
    const std::vector<crim::Instruction> all = DecodeAll(kCode, kBase);
    CHECK(all.size() == 15);

    CHECK(all[0].IsPush());
    CHECK(all[1].IsStackAllocation());
    CHECK(all[3].Immediate() == 0x1337);
    CHECK(all[5].IsCondBranch());
    CHECK(all[5].IsMnemonic(Mnemonic::JZ));
    CHECK(all[5].BranchTarget() == all[7].Ip());
    CHECK(all[5].TestsFlag(crim::CpuFlag::ZF));
    CHECK(all[5].BranchConditionFlags().has_value());
    CHECK(all[6].IsCall());
    CHECK(all[6].MemoryTarget() == all[6].NextIp() + 0x100);
    CHECK(all[7].Operand(1).Segment() == Register::GS);
    CHECK(all[7].MemoryTarget() == 0x30);
    CHECK(all[8].IsMnemonic(Mnemonic::MOVAPS));
    CHECK(crim::IsXmm(all[8].Operand(0).Register()));
    CHECK(all[9].IsLea());
    CHECK(all[12].IsRet());
    CHECK(all[13].IsInt3());
    CHECK(all[8]->ToString() == "movaps xmm0, xmm1");
}

static void TestReferences() {
    const auto instructions = DecodeAll(kCode, kBase);
    size_t expected = 0;
    for (const auto& instruction : instructions) {
        crim::References references;
        CHECK(crim::Decode(instruction.Bytes(), instruction.Ip(), references));
        CHECK(references.length == instruction.Length());
        CHECK(references.mnemonic == instruction.Mnemonic());
        CHECK(references.targets[0] == instruction.Operand(0).Target());
        CHECK(references.targets[1] == instruction.Operand(1).Target());
        expected += references.targets[0] || references.targets[1];
    }
    size_t visited = 0;
    const auto consumed = crim::Decode(kCode, kBase, [&](uint64_t, const crim::References&) {
        ++visited;
        return true;
    });
    CHECK(consumed == kCode.size());
    CHECK(visited == expected);
    visited = 0;
    CHECK(crim::Decode(kCode, kBase, [&](uint64_t, const crim::References&) {
              ++visited;
              return false;
          }) == 13);
    CHECK(visited == 1);
    CHECK(crim::Decode(kCode, kBase, [](uint64_t, const crim::References&) { return true; }, 7) == 13);
}

static void TestInfo() {
    CHECK(crim::ToString(Mnemonic::MOVAPS) == "movaps");
    CHECK(crim::ToString(Mnemonic::IN) == "in");
    CHECK(crim::ToString(Mnemonic::OUT) == "out");
    CHECK(crim::ToString(Register::GS) == "gs");
    CHECK(crim::ToString(Register::RAX) == "rax");
    CHECK(crim::ClassOf(Register::XMM3) == crim::RegClass::XMM);
    CHECK(crim::WidthOf(Register::EAX) == 32);
    CHECK(crim::LargestEnclosing(Register::AL) == Register::RAX);
    CHECK(crim::IsSameRegister(Register::AX, Register::RAX));
    CHECK(crim::AllMnemonicsExcept(Mnemonic::MOV, Mnemonic::JMP).size() ==
          static_cast<size_t>(Mnemonic::MAX_VALUE) - 2);
}

static void TestLocal() {
    const uint64_t address = reinterpret_cast<uint64_t>(&GetCurrentProcessId);
    crim::Instruction instr = crim::Decode(address);
    CHECK(instr);
    CHECK(instr->Ip() == address);

    const auto instructions = DecodeAll(std::span(kCode), address, 4);
    CHECK(!instructions.empty());
}

int main() {
    TestSingle();
    TestDecode();
    TestReferences();
    TestInfo();
    TestLocal();

    if (failures) {
        std::printf("%d checks failed\n", failures);
        return EXIT_FAILURE;
    }

    std::printf("all checks passed\n");
    return EXIT_SUCCESS;
}
