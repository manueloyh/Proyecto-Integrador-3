"""Build the P3 bench or local switch app, not the production gateway. Never flashes a target."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess

ROOT = Path(__file__).resolve().parents[1]
BENCH = ROOT / 'Software/firmware/bench/p3'
VENDOR = ROOT / 'Software/firmware/stm32'
OUT = ROOT / 'build/p3'

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--arm-bin', default=os.environ.get('ARM_GCC_BIN'))
    parser.add_argument('--local', action='store_true', help='Build maintained-switch app, not SWD pulse bench')
    args = parser.parse_args()
    global OUT
    if args.local: OUT = ROOT / 'build/local'
    suffix = '.exe' if os.name == 'nt' else ''
    cc = Path(args.arm_bin) / ('arm-none-eabi-gcc'+suffix) if args.arm_bin else shutil.which('arm-none-eabi-gcc')
    if not cc or not Path(cc).is_file():
        parser.error('Set ARM_GCC_BIN or --arm-bin to the installed ARM GCC bin directory')
    cc=Path(cc)
    OUT.mkdir(parents=True,exist_ok=True)
    flags=['-mcpu=cortex-m3','-mthumb','-mfloat-abi=soft','-Os','-g3',
           '-ffunction-sections','-fdata-sections','--specs=nano.specs']
    if args.local: flags += ['-DP3_LOCAL_APP=1']
    sources=[BENCH / n for n in ('p3_protocol.c','p3_commission.c','p3_target.c','p3_runtime.c','p3_local.c','p3_pot.c','p3_adc.c')]
    sources += [VENDOR/'Core/Src/system_stm32f1xx.c',VENDOR/'Core/Startup/startup_stm32f103c8tx.s']
    includes=[BENCH,VENDOR/'Drivers/CMSIS/Include',VENDOR/'Drivers/CMSIS/Device/ST/STM32F1xx/Include']
    objects=[]
    for source in sources:
        obj=OUT/(source.stem+'.o')
        command=[str(cc),*flags,'-c',str(source),'-o',str(obj)]
        if source.suffix=='.c':
            command+=['-std=c11','-Wall','-Wextra','-Werror','-DSTM32F103xB','-DHSE_VALUE=8000000u','-fstack-usage']
            for inc in includes: command+=['-I',str(inc)]
        subprocess.run(command,check=True)
        objects.append(str(obj))
    elf=OUT/'p3_bench.elf'
    linker=BENCH/'STM32F103C8-p3.ld'
    subprocess.run([str(cc),*flags,*objects,'-T',str(linker),'--specs=nosys.specs',
                    '-nostartfiles','-Wl,--gc-sections','-Wl,-Map='+str(OUT/'p3_bench.map'),
                    '-Wl,--start-group','-lc','-lm','-Wl,--end-group','-o',str(elf)],check=True)
    nm=subprocess.check_output([str(cc.parent/('arm-none-eabi-nm'+suffix)),'-n',str(elf)],text=True)
    mailbox=[line for line in nm.splitlines() if line.endswith(' g_p3')]
    if len(mailbox)!=1 or int(mailbox[0].split()[0],16)!=0x20000000:
        raise RuntimeError('Mailbox placement mismatch; do not use this build')
    for fmt,ext in [('binary','bin'),('ihex','hex')]:
        subprocess.run([str(cc.parent/('arm-none-eabi-objcopy'+suffix)),'-O',fmt,str(elf),str(OUT/('p3_bench.'+ext))],check=True)
    memory=subprocess.check_output([str(cc.parent/('arm-none-eabi-size'+suffix)),str(elf)],text=True)
    files=[*sources,*BENCH.glob('*.h'),linker,Path(__file__)]
    report={'target':'STM32F103x8, 64 KiB Flash / 20 KiB RAM, HSE 8 MHz required',
            'mailbox':'0x20000000','status':'compiled; NOT flashed or HIL validated',
            'compiler':subprocess.check_output([str(cc),'--version'],text=True).splitlines()[0],
            'memory':memory,
            'sources':{p.relative_to(ROOT).as_posix():hashlib.sha256(p.read_bytes()).hexdigest() for p in files},
            'artifacts':{p.name:hashlib.sha256(p.read_bytes()).hexdigest() for p in [elf,OUT/'p3_bench.bin',OUT/'p3_bench.hex']}}
    (OUT/'build-report.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
    print(memory)
    print('Local app built; starts OFF and waits for switch release. No target programmed.' if args.local else
          'P3 build OK: starts idle, explicit SWD command required. No target programmed.')
if __name__=='__main__':
    main()
