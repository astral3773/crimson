#ifndef CRIM_TYPES_H_
#define CRIM_TYPES_H_

#include <cstddef>
#include <cstdint>

namespace crim {

inline constexpr size_t kMaxInstructionLength = 15;
inline constexpr size_t kMaxOperandCount = 10;
inline constexpr size_t kNoOperand = static_cast<size_t>(-1);

enum class MachineMode : uint8_t {
    LONG_64,
    LONG_COMPAT_32,
    LEGACY_32,
};

using DecoderFeatures = uint8_t;

struct DecoderFeature {
    enum : DecoderFeatures {
        MPX = 1u << 0,
        CET = 1u << 1,
        LZCNT = 1u << 2,
        TZCNT = 1u << 3,
        WBNOINVD = 1u << 4,
        CLDEMOTE = 1u << 5,
        IPREFETCH = 1u << 6,
        ALL = MPX | CET | LZCNT | TZCNT | WBNOINVD | CLDEMOTE | IPREFETCH,
    };
};

enum class OperandType : uint8_t {
    UNUSED,
    REGISTER,
    MEMORY,
    POINTER,
    IMMEDIATE,
};

enum class OperandVisibility : uint8_t {
    INVALID,
    EXPLICIT,
    IMPLICIT,
    HIDDEN,
};

enum class OperandEncoding : uint8_t {
    NONE,
    MODRM_REG,
    MODRM_RM,
    OPCODE,
    NDSNDD,
    IS4,
    MASK,
    DISP8,
    DISP16,
    DISP32,
    DISP64,
    DISP16_32_64,
    DISP32_32_64,
    DISP16_32_32,
    UIMM8,
    UIMM16,
    UIMM32,
    UIMM64,
    UIMM16_32_64,
    UIMM32_32_64,
    UIMM16_32_32,
    SIMM8,
    SIMM16,
    SIMM32,
    SIMM64,
    SIMM16_32_64,
    SIMM32_32_64,
    SIMM16_32_32,
    JIMM8,
    JIMM16,
    JIMM32,
    JIMM64,
    JIMM16_32_64,
    JIMM32_32_64,
    JIMM16_32_32,
};

enum class MemoryType : uint8_t {
    INVALID,
    MEM,
    AGEN,
    MIB,
    VSIB,
};

enum class ElementType : uint8_t {
    INVALID,
    STRUCT,
    UINT,
    INT,
    FLOAT16,
    FLOAT32,
    FLOAT64,
    FLOAT80,
    BFLOAT16,
    LONGBCD,
    CC,
};

enum class Encoding : uint8_t {
    LEGACY,
    AMD_3DNOW,
    XOP,
    VEX,
    EVEX,
    MVEX,
};

enum class MaskMode : uint8_t {
    INVALID,
    DISABLED,
    MERGING,
    ZEROING,
    CONTROL,
    CONTROL_ZEROING,
};

enum class RoundingMode : uint8_t {
    INVALID,
    RN,
    RD,
    RU,
    RZ,
};

enum class RegClass : uint8_t {
    INVALID,
    GPR8,
    GPR16,
    GPR32,
    GPR64,
    X87,
    MMX,
    XMM,
    YMM,
    ZMM,
    TMM,
    FLAGS,
    IP,
    SEGMENT,
    TABLE,
    TEST,
    CONTROL,
    DEBUG,
    MASK,
    BOUND,
};

using OperandActions = uint8_t;

struct OperandAction {
    enum : OperandActions {
        READ = 0x01,
        WRITE = 0x02,
        CONDREAD = 0x04,
        CONDWRITE = 0x08,
        READWRITE = READ | WRITE,
        MASK_READ = READ | CONDREAD,
        MASK_WRITE = WRITE | CONDWRITE,
    };
};

using CpuFlags = uint32_t;

struct CpuFlag {
    enum : CpuFlags {
        CF = 1u << 0,
        PF = 1u << 2,
        AF = 1u << 4,
        ZF = 1u << 6,
        SF = 1u << 7,
        TF = 1u << 8,
        IF = 1u << 9,
        DF = 1u << 10,
        OF = 1u << 11,
        IOPL = 1u << 12,
        NT = 1u << 14,
        RF = 1u << 16,
        VM = 1u << 17,
        AC = 1u << 18,
        VIF = 1u << 19,
        VIP = 1u << 20,
        ID = 1u << 21,
    };
};

using Attributes = uint64_t;

struct Attribute {
    enum : Attributes {
        HAS_MODRM = 1ull << 0,
        HAS_SIB = 1ull << 1,
        HAS_REX = 1ull << 2,
        HAS_XOP = 1ull << 3,
        HAS_VEX = 1ull << 4,
        HAS_EVEX = 1ull << 5,
        HAS_MVEX = 1ull << 6,
        IS_RELATIVE = 1ull << 7,
        IS_PRIVILEGED = 1ull << 8,
        CPUFLAG_ACCESS = 1ull << 9,
        CPU_STATE_CR = 1ull << 10,
        CPU_STATE_CW = 1ull << 11,
        FPU_STATE_CR = 1ull << 12,
        FPU_STATE_CW = 1ull << 13,
        XMM_STATE_CR = 1ull << 14,
        XMM_STATE_CW = 1ull << 15,
        ACCEPTS_LOCK = 1ull << 16,
        ACCEPTS_REP = 1ull << 17,
        ACCEPTS_REPE = 1ull << 18,
        ACCEPTS_REPZ = ACCEPTS_REPE,
        ACCEPTS_REPNE = 1ull << 19,
        ACCEPTS_REPNZ = ACCEPTS_REPNE,
        ACCEPTS_BND = 1ull << 20,
        ACCEPTS_XACQUIRE = 1ull << 21,
        ACCEPTS_XRELEASE = 1ull << 22,
        ACCEPTS_HLE_WITHOUT_LOCK = 1ull << 23,
        ACCEPTS_BRANCH_HINTS = 1ull << 24,
        ACCEPTS_NOTRACK = 1ull << 25,
        ACCEPTS_SEGMENT = 1ull << 26,
        HAS_LOCK = 1ull << 27,
        HAS_REP = 1ull << 28,
        HAS_REPE = 1ull << 29,
        HAS_REPZ = HAS_REPE,
        HAS_REPNE = 1ull << 30,
        HAS_REPNZ = HAS_REPNE,
        HAS_BND = 1ull << 31,
        HAS_XACQUIRE = 1ull << 32,
        HAS_XRELEASE = 1ull << 33,
        HAS_BRANCH_NOT_TAKEN = 1ull << 34,
        HAS_BRANCH_TAKEN = 1ull << 35,
        HAS_NOTRACK = 1ull << 36,
        HAS_SEGMENT_CS = 1ull << 37,
        HAS_SEGMENT_SS = 1ull << 38,
        HAS_SEGMENT_DS = 1ull << 39,
        HAS_SEGMENT_ES = 1ull << 40,
        HAS_SEGMENT_FS = 1ull << 41,
        HAS_SEGMENT_GS = 1ull << 42,
        HAS_SEGMENT = HAS_SEGMENT_CS | HAS_SEGMENT_SS | HAS_SEGMENT_DS |
            HAS_SEGMENT_ES | HAS_SEGMENT_FS | HAS_SEGMENT_GS,
        HAS_OPERANDSIZE = 1ull << 43,
        HAS_ADDRESSSIZE = 1ull << 44,
        HAS_EVEX_B = 1ull << 45,
    };
};

}

#endif
