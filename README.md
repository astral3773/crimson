# crimson

A small C++ wrapper around [Zydis](https://github.com/zyantific/zydis) for x86-64 disassembly. One header, namespace `crim`.

```cpp
#include <crimson.h>

crim::Instruction instr = crim::Decode(address);

instr->Mnemonic();
instr->IsMnemonic(Mnemonic::JMP);
instr->IsCondBranch();
instr->MemoryTarget();
instr->Immediate();
instr->ToString();
```

Registers and mnemonics keep the Zydis names: `Register::RAX`, `Register::GS`, `Mnemonic::MOVAPS`.

## Example

```cpp
#include <crimson.h>

#include <cstdio>

using crim::Mnemonic;
using crim::Register;

int main() {
    const uint8_t code[] = {
        0x40, 0x53,                                // push rbx
        0x48, 0x83, 0xEC, 0x20,                    // sub rsp, 0x20
        0x48, 0x8B, 0x05, 0x10, 0x00, 0x00, 0x00,  // mov rax, [rip+0x10]
        0xB8, 0x37, 0x13, 0x00, 0x00,              // mov eax, 0x1337
        0x85, 0xC0,                                // test eax, eax
        0x74, 0x05,                                // jz +5
        0xE8, 0x00, 0x01, 0x00, 0x00,              // call +0x100
        0x0F, 0x28, 0xC1,                          // movaps xmm0, xmm1
        0x48, 0x83, 0xC4, 0x20,                    // add rsp, 0x20
        0x5B,                                      // pop rbx
        0xC3,                                      // ret
    };

    // pretend the bytes live here
    const uint64_t base = 0x140001000;

    std::span<const uint8_t> bytes(code);
    uint64_t ip = base;
    while (!bytes.empty()) {
        auto instr = crim::Decode(bytes, ip);
        if (!instr) break;
        bytes = bytes.subspan(instr.Length());
        ip = instr.NextIp();
        std::printf("%llx  %s\n", instr->Ip(), instr->ToString().c_str());

        // where a call or jump lands
        if (instr->IsCall() || instr->IsCondBranch()) {
            std::printf("    target    %llx\n", instr->BranchTarget());
        }

        // rip relative memory as an absolute address
        if (instr->IsRipRelative()) {
            std::printf("    memory    %llx\n", instr->MemoryTarget());
        }

        // the immediate, whatever size it was encoded as
        if (instr->IsMnemonic(Mnemonic::MOV) && instr->HasImmediate()) {
            std::printf("    immediate %#llx\n", instr->Immediate());
        }

        // operands are just a range
        for (auto& op : instr->VisibleOperands()) {
            if (op.IsRegister(Register::XMM0)) {
                std::printf("    writes xmm0\n");
            }
        }
    }
}
```

```
140001000  push rbx
140001002  sub rsp, 0x20
140001006  mov rax, [0x000000014000101D]
    memory    14000101d
14000100d  mov eax, 0x1337
    immediate 0x1337
140001012  test eax, eax
140001014  jz 0x000000014000101B
    target    14000101b
140001016  call 0x000000014000111B
    target    14000111b
14000101b  movaps xmm0, xmm1
    writes xmm0
14000101e  add rsp, 0x20
140001022  pop rbx
140001023  ret
```

## Reference scanning

`Decode(bytes, ip, references)` fills a `crim::References` value with the instruction length,
mnemonic, and resolved targets for its first two visible operands. Full operand information
remains available through the single-instruction `Decode(bytes, ip)` overload.

For buffered scans, `Decode(bytes, ip, callback, limit)` configures the decoder once and returns
the number of consumed bytes. The callback receives `(address, const crim::References&)` only
for instructions with nonzero resolved targets. Returning false stops the scan. Invalid bytes
advance by one; `limit` bounds instruction start offsets while the full buffer remains available
to finish a boundary instruction. Remote reads and buffer ownership belong to the caller.

## Building

```
git clone --recursive https://github.com/astral3773/crimson
cmake -S . -B build
cmake --build build --config Release
```

To use it from another CMake project:

```cmake
add_subdirectory(crimson)
target_link_libraries(app PRIVATE crimson)
```

Needs C++20.
