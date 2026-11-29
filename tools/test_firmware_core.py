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
APP = ROOT / "Software/firmware/stm32/App"
FW_PLATFORM = ROOT / "Software/firmware/stm32/Platform/STM32F103"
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
    out = OUT / ("arm" if args.arm else "native")
    out.mkdir(parents=True, exist_ok=True)
    sources = sorted(p for p in APP.rglob("*.c") if "Tasks" not in p.relative_to(APP).parts)
    includes = [APP / name for name in ("Domain", "Protocol", "Services", "Config")]
    includes.append(ROOT / "Software/firmware/bench/p3")
    flags = ["-std=c11", "-Wall", "-Wextra", "-Werror", "-Wpedantic", "-O2"]
    if args.sanitize:
        if args.arm or os.name == 'nt': parser.error('--sanitize requires native Linux GCC/Clang')
        flags += ['-fsanitize=address,undefined','-fno-omit-frame-pointer']
    for directory in [*includes, out]:
        flags += ["-I", str(directory)]
    if args.arm:
        for source in sources:
            target = out / source.relative_to(APP).with_suffix(".o")
            target.parent.mkdir(parents=True, exist_ok=True)
            subprocess.run([cc, *args.cc_arg, *flags, "-mcpu=cortex-m3", "-mthumb", "-ffreestanding",
                            "-c", str(source), "-o", str(target)], check=True)
        report = {"status": "ARM Cortex-M3 objects compiled; no ELF or HIL", "module_count": len(sources),
                  "compiler": subprocess.check_output([cc, "--version"], text=True).splitlines()[0],
                  "sources": {p.relative_to(ROOT).as_posix(): hashlib.sha256(p.read_bytes()).hexdigest()
                              for p in [*sources, *APP.rglob("*.h")]}}
        (out / "report.json").write_text(json.dumps(report, indent=2)+"\n", encoding="utf-8")
        print(f"ARM: {len(sources)} portable modules compiled; no ELF, no board execution.")
        return
    flags += ['-I',str(ROOT/'tests/firmware/fakes'),'-I',str(APP/'Tasks'),'-I',str(FW_PLATFORM)]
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
    (out / "vectors.h").write_text("\n".join([*header, "};\n"]), encoding="utf-8")
    # Synthetic frames derived from observed datapoint values, not exported bus frames.
    import binascii
    header = ["typedef struct { unsigned ga, size, value, length; unsigned char bytes[41]; } EtsVector;",
              "static const EtsVector ets_vectors[] = {"]
    evidence = []
    for name in ("ets-a-relativo-20261124.json", "ets-b-relativo-20261124.json"):
        record_path = ROOT / "tests/results" / name
        evidence.append(record_path)
        for event in json.loads(record_path.read_text(encoding="utf-8"))["observed_sequence"]:
            a,b,c = map(int, event["ga"].split("/"))
            ga, value = (a << 11) | (b << 8) | c, int(event["raw_hex"],16)
            tp = bytearray.fromhex("BC10010000E10080")
            tp[3], tp[4], tp[7] = ga >> 8, ga &255, 0x80 | value
            check = 255
            for byte in tp: check ^= byte
            tp.append(check)
            frame = bytes([0xA5,0x5A,1,1,len(header)&255,len(tp),0]) + tp
            frame += binascii.crc_hqx(frame[2:],0xFFFF).to_bytes(2,"little")
            header.append("{%d,%d,%d,%d,{%s}}," % (ga,1 if event["dpt"]=="1.001" else 4,
                          value,len(frame),",".join(str(x) for x in frame)))
    header.append("};\n#define ETS_VECTOR_COUNT (sizeof(ets_vectors)/sizeof(ets_vectors[0]))\n")
    (out / "ets_vectors.h").write_text("\n".join(header), encoding="utf-8")
    control_fixture = ROOT / 'tests/fixtures/kvt-v1/control-profile1.json'
    control_vectors = json.loads(control_fixture.read_text())['vectors']
    (out/'host_control_vectors.h').write_text("\n".join(
        "static const unsigned char control_" + v['name'] + "[]={" +
        ",".join(str(b) for b in bytes.fromhex(v['hex'])) + "};" for v in control_vectors)+"\n")
    evidence.append(control_fixture)
    tests = sorted((ROOT / 'tests/firmware').glob('test_*.c'))
    cmsis = ROOT / "Software/firmware/stm32/Drivers/CMSIS"
    results = []
    for test in tests:
        exe = out / (test.stem + (".exe" if os.name == "nt" else ""))
        test_flags=[]
        if test.stem in ('test_phy','test_host_pa3','test_irq_priority'):
            # Register doubles use 32-bit ARM CMSIS headers on the native host.
            # Keep -Werror for the project and treat the vendor headers as system includes.
            test_flags = [
                "-DSTM32F103xB",
                "-isystem", str(cmsis / "Include"),
                "-isystem", str(cmsis / "Device/ST/STM32F1xx/Include"),
            ]
        command = [cc, *args.cc_arg, *flags, *test_flags, *map(str, sources), *[str(ROOT / "Software/firmware/bench/p3" / n) for n in ("p3_pot.c","p3_commission.c","p3_protocol.c")], str(test), "-o", str(exe)]
        subprocess.run(command, check=True)
        result = subprocess.run([str(exe)], capture_output=True, text=True, timeout=30)
        print(result.stdout, end="")
        if result.stderr: print(result.stderr, end="", file=sys.stderr)
        result.check_returncode()
        results.append(result.stdout.strip())
    report = {"status": "native software tests passed; no HIL", "output": results,
              "compiler": subprocess.check_output([cc, *args.cc_arg, "--version"], text=True).splitlines()[0],
              "sources": {str(p.relative_to(ROOT)).replace("\\", "/"): hashlib.sha256(p.read_bytes()).hexdigest()
                          for p in [*sources, *APP.rglob("*.h"), *tests, *evidence, *(APP/"Tasks").glob("*.c"), *FW_PLATFORM.glob("*.[ch]"), *(ROOT/"tests/firmware/fakes").glob("*.h"), ROOT/"Software/firmware/board_profile.h", ROOT/"Software/firmware/bench/p3/p3_commission.c", ROOT/"Software/firmware/bench/p3/p3_protocol.c", ROOT / "Software/firmware/bench/p3/p3_pot.c", ROOT / "Software/firmware/bench/p3/p3_pot.h", Path(__file__)]}}
    (out / "report.json").write_text(json.dumps(report, indent=2), encoding="utf-8")


if __name__ == "__main__":
    try:
        main()
    except (OSError, subprocess.CalledProcessError) as error:
        print(f"ERROR: {error}", file=sys.stderr)
        sys.exit(1)
