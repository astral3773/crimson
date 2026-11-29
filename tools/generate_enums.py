import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
GENERATED = ROOT / "third_party" / "zydis" / "include" / "Zydis" / "Generated"
OUTPUT = ROOT / "include" / "crim"

WINDOWS_MACROS = ["IN", "OUT"]

TARGETS = [
    ("EnumMnemonic.h", "ZYDIS_MNEMONIC_", "Mnemonic", "uint16_t", "mnemonic.h"),
    ("EnumRegister.h", "ZYDIS_REGISTER_", "Register", "uint16_t", "register.h"),
    ("EnumInstructionCategory.h", "ZYDIS_CATEGORY_", "Category", "uint8_t", "category.h"),
]


def parse(path, prefix):
    names = []
    for line in path.read_text().splitlines():
        match = re.match(r"\s*" + prefix + r"([A-Za-z0-9_]+)\s*(=\s*([A-Za-z0-9_]+))?\s*,?", line)
        if not match:
            continue
        name = match.group(1)
        if name == "REQUIRED_BITS":
            continue
        alias = match.group(3)
        if alias and alias.startswith(prefix):
            alias = alias[len(prefix):]
        names.append((name, alias))
    return names


def emit(names, enum, underlying, out):
    guard = "CRIM_" + out.upper().replace(".", "_") + "_"
    lines = ["#ifndef " + guard, "#define " + guard, "", "#include <cstdint>", ""]
    present = [m for m in WINDOWS_MACROS if any(n == m for n, _ in names)]
    for macro in present:
        lines += ["#ifdef " + macro, "#undef " + macro, "#endif"]
    if present:
        lines.append("")
    lines += ["namespace crim {", "", "enum class " + enum + " : " + underlying + " {"]
    for name, alias in names:
        lines.append("    " + name + (" = " + alias if alias else "") + ",")
    lines += ["};", "", "}", "", "#endif", ""]
    (OUTPUT / out).write_text("\n".join(lines), newline="\n")


def main():
    OUTPUT.mkdir(parents=True, exist_ok=True)
    for source, prefix, enum, underlying, out in TARGETS:
        names = parse(GENERATED / source, prefix)
        if not names:
            sys.exit("no entries parsed from " + source)
        emit(names, enum, underlying, out)
        print(out, len(names))


if __name__ == "__main__":
    main()
