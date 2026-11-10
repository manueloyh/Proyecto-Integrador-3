"""Compile and run portable C firmware tests; no MCU, serial or network access.

HOST_CC selects one executable (gcc/clang); extra compiler driver arguments can
be repeated with --cc-arg, e.g. --cc /path/to/zig --cc-arg cc.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
APP = ROOT / "firmware/stm32/App"
OUT = ROOT / "build/firmware-core"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cc", default=os.environ.get("HOST_CC", "cc"))
    parser.add_argument("--cc-arg", action="append", default=[])
    parser.add_argument("--arm", action="store_true", help="Compile Cortex-M3 objects only; do not execute/link firmware")
    parser.add_argument("--sanitize", action="store_true", help="ASan/UBSan native builds (Linux GCC/Clang)")
    args = parser.parse_args()
    cc = shutil.which(args.cc)
    if not cc:
        parser.error("Compiler unavailable: set HOST_CC or --cc (native gcc/clang, or ARM GCC with --arm)")
    OUT.mkdir(parents=True, exist_ok=True)
    sources = sorted(p for p in APP.rglob("*.c") if "Tasks" not in p.relative_to(APP).parts)
    includes = [APP / name for name in ("Domain", "Protocol", "Services", "Config", "Drivers")]
    flags = ["-std=c11", "-Wall", "-Wextra", "-Werror", "-Wpedantic", "-O2"]
    if args.sanitize:
        if args.arm or os.name == 'nt': parser.error('--sanitize requires native Linux GCC/Clang')
        flags += ['-fsanitize=address,undefined','-fno-omit-frame-pointer']
    for directory in [*includes, OUT]:
        flags += ["-I", str(directory)]
    if args.arm:
        for source in sources:
            target = OUT / source.relative_to(APP).with_suffix(".o")
            target.parent.mkdir(parents=True, exist_ok=True)
            subprocess.run([cc, *args.cc_arg, *flags, "-mcpu=cortex-m3", "-mthumb", "-ffreestanding",
                            "-c", str(source), "-o", str(target)], check=True)
        print(f"ARM: {len(sources)} portable modules compiled; no ELF, no board execution.")
        return
    fixture = json.loads((ROOT / "tests/fixtures/kvt-v1/documented-vectors.json").read_text(encoding="utf-8"))
    vectors = [bytes.fromhex(v["host_hex"]) for v in fixture["vectors"]]
    vectors += [bytes.fromhex(s) for s in (
        "A5 5A 01 01 00 09 00 BC 10 01 00 02 E1 00 81 30 FD 3E",
        "A5 5A 01 01 01 09 00 BC 10 01 00 02 E1 00 80 31 98 1E",
        "A5 5A 01 02 2A 09 00 BC 10 FF 00 03 E1 00 81 CF 0B 2B",
        "A5 5A 01 02 2A 09 00 BC 10 FF 00 03 E1 00 80 CE 1B 08",
        "A5 5A 01 03 2A 01 00 00 B7 CD",
    )]  # Architecture V1 section 19; preserve byte-for-byte.
    header = ["typedef struct { unsigned length; unsigned char bytes[41]; } TestVector;",
              f"#define VECTOR_COUNT {len(vectors)}u", "static const TestVector vectors[] = {"]
    header += ["{%d,{%s}}," % (len(v), ",".join(str(b) for b in v)) for v in vectors]
    (OUT / "vectors.h").write_text("\n".join([*header, "};\n"]), encoding="utf-8")
    tests = sorted((ROOT / 'tests/firmware').glob('test_*.c'))
    results = []
    for test in tests:
        exe = OUT / (test.stem + (".exe" if os.name == "nt" else ""))
        command = [cc, *args.cc_arg, *flags, *map(str, sources), str(test), "-o", str(exe)]
        subprocess.run(command, check=True)
        result = subprocess.run([str(exe)], check=True, capture_output=True, text=True)
        print(result.stdout, end=""); results.append(result.stdout.strip())
    report = {"status": "native software tests passed; no HIL", "output": results,
              "compiler": subprocess.check_output([cc, *args.cc_arg, "--version"], text=True).splitlines()[0],
              "sources": {str(p.relative_to(ROOT)).replace("\\", "/"): hashlib.sha256(p.read_bytes()).hexdigest()
                          for p in [*sources, *APP.rglob("*.h"), *tests, Path(__file__)]}}
    (OUT / "report.json").write_text(json.dumps(report, indent=2), encoding="utf-8")


if __name__ == "__main__":
    try:
        main()
    except (OSError, subprocess.CalledProcessError) as error:
        print(f"ERROR: {error}", file=sys.stderr)
        sys.exit(1)
