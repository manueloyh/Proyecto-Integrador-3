"""Build the separate CMSIS/FreeRTOS V1 target. Never flashes a board."""
from pathlib import Path
import argparse
import hashlib
import json
import os
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
FW = ROOT / 'firmware/stm32'
OUT = ROOT / 'build/stm32-v1'

def run(args):
    subprocess.run(list(map(str,args)),check=True)

def main():
    global OUT
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--synthetic',action='store_true',help='Link enabled synthetic fixture for memory checks ONLY; no HEX/BIN')
    options = parser.parse_args()
    if options.synthetic: OUT = ROOT / 'build/stm32-v1-synthetic-NOT-FOR-FLASH'
    suffix = '.exe' if os.name == 'nt' else ''
    arm = os.environ.get('ARM_GCC_BIN')
    compiler = Path(arm) / ('arm-none-eabi-gcc' + suffix) if arm else shutil.which('arm-none-eabi-gcc')
    if not compiler or not Path(compiler).is_file():
        raise RuntimeError('Set ARM_GCC_BIN or add arm-none-eabi-gcc to PATH')
    compiler = Path(compiler)
    platform = FW / 'Platform/STM32F103'
    kernel = FW / 'Middlewares/FreeRTOS'
    manifest = json.loads((kernel / 'UPSTREAM.json').read_text())
    for rel,digest in manifest['files'].items():
        if hashlib.sha256((kernel / rel).read_bytes()).hexdigest() != digest:
            raise RuntimeError(f'FreeRTOS upstream file changed: {rel}')
    includes = [platform, kernel/'include',kernel/'portable/GCC/ARM_CM3',
        FW/'Drivers/CMSIS/Device/ST/STM32F1xx/Include',FW/'Drivers/CMSIS/Include']
    includes += [p for p in (FW/'App').iterdir() if p.is_dir()]
    sources = sorted((FW/'App').rglob('*.c')) + sorted(platform.glob('*.c'))
    sources += [kernel/name for name in ('tasks.c','queue.c','list.c','portable/GCC/ARM_CM3/port.c')]
    sources += [FW/'Core/Src/system_stm32f1xx.c',FW/'Core/Startup/startup_stm32f103c8tx.s']
    OUT.mkdir(parents=True,exist_ok=True)
    flags = ['-mcpu=cortex-m3','-mthumb','-mfloat-abi=soft','-Os','-g3',
        '-ffunction-sections','-fdata-sections','--specs=nano.specs']
    if options.synthetic:
        flags += ['-DSHB_SYNTHETIC_BUILD','-I',str(ROOT/'tests/firmware')]
    objects = []
    for source in sources:
        target = OUT / source.relative_to(FW).with_suffix('.o')
        target.parent.mkdir(parents=True,exist_ok=True)
        args = [compiler,*flags]
        if source.suffix == '.c':
            args += ['-std=c11','-DSTM32F103xB','-Wall','-Wextra','-Werror','-fstack-usage']
            for include in includes: args += ['-I',include]
        else: args += ['-x','assembler-with-cpp']
        args += ['-c',source,'-o',target]
        run(args); objects.append(target)
    # Keep the original linker untouched; only this target sets no heap and 1536 B MSP.
    linker = (FW/'STM32F103C8TX_FLASH.ld').read_text()
    if linker.count('_Min_Heap_Size = 0x200;') != 1 or linker.count('_Min_Stack_Size = 0x400;') != 1:
        raise RuntimeError('Original linker changed: review V1 heap/MSP derivation')
    linker = linker.replace('_Min_Heap_Size = 0x200;', '_Min_Heap_Size = 0x0;')
    linker = linker.replace('_Min_Stack_Size = 0x400;', '_Min_Stack_Size = 0x600;')
    (OUT/'v1.ld').write_text(linker)
    elf = OUT/'shbridge_v1.elf'
    run([compiler,*flags,'-nostartfiles',*objects,'-T',OUT/'v1.ld','--specs=nosys.specs',
        '-Wl,--gc-sections','-Wl,-Map='+str(OUT/'shbridge_v1.map'),'-lc','-o',elf])
    memory = subprocess.check_output([str(compiler.parent/('arm-none-eabi-size'+suffix)),str(elf)],text=True)
    text,data,bss = map(int,memory.splitlines()[1].split()[:3])
    if text+data > 65536 or data+bss > 18432:
        raise RuntimeError('Flash/RAM budget exceeded (includes >=2 KiB free RAM requirement)')
    symbols = subprocess.check_output([str(compiler.parent/('arm-none-eabi-nm'+suffix)),'--defined-only',str(elf)],text=True)
    forbidden = {'malloc','free','_malloc_r','_free_r','_sbrk','pvPortMalloc','vPortFree'}
    if any(line.split()[-1] in forbidden for line in symbols.splitlines() if line.split()):
        raise RuntimeError('Heap allocation linked into the static V1 target')
    if not options.synthetic:
        for fmt,extension in [('ihex','hex'),('binary','bin')]:
            run([compiler.parent/('arm-none-eabi-objcopy'+suffix),'-O',fmt,elf,OUT/('shbridge_v1.'+extension)])
    report = {'target':'V1 CMSIS + FreeRTOS V11.1.0','flash':text+data,'reserved_ram':data+bss,
        'ram_uncommitted':20480-data-bss,'elf_sha256':hashlib.sha256(elf.read_bytes()).hexdigest(),
        'status':('Synthetic fixture; NEVER FLASH' if options.synthetic else 'Compiled only. Default bus TX inhibited, channels disabled, host READY wire absent.'),
        'configuration':hashlib.sha256((ROOT/'tests/firmware/bench_config_synthetic.h' if options.synthetic else platform/'board_config.h').read_bytes()).hexdigest(),
        'compiler':subprocess.check_output([str(compiler),'--version'],text=True).splitlines()[0],
        'sources':{p.relative_to(ROOT).as_posix():hashlib.sha256(p.read_bytes()).hexdigest() for p in sources},
        'inputs':{p.relative_to(ROOT).as_posix():hashlib.sha256(p.read_bytes()).hexdigest()
                  for p in sorted(set([*sources, *(FW/'App').rglob('*.h'), *platform.glob('*.h'),
                      *(kernel/'include').glob('*.h'),kernel/'portable/GCC/ARM_CM3/portmacro.h',
                      kernel/'UPSTREAM.json',FW/'STM32F103C8TX_FLASH.ld',Path(__file__),
                      ROOT/'tests/firmware/bench_config_synthetic.h']))}}
    (OUT/'build-report.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
    print(memory)
    print('V1 built. NOT flashed or HIL-validated. Read docs/firmware/target-v1.md before use.')

if __name__ == '__main__':
    try: main()
    except (OSError,RuntimeError,subprocess.CalledProcessError) as error:
        print(f'ERROR: {error}',file=sys.stderr); sys.exit(1)
