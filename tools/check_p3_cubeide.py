"""Validate a bench configuration with CubeIDE's own headless builder. No debugger/MCU access."""
import argparse
import json
import os
import hashlib
import shutil
from pathlib import Path
import re
import subprocess
import time
ROOT=Path(__file__).resolve().parents[1]

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--ide',required=True,help='Installed stm32cubeidec executable')
    p.add_argument('--workspace',default=str(ROOT/'build/cubeide-p3-check'))
    p.add_argument('--configuration', choices=['P3_Debug','Local_Debug','Gateway_Debug'], default='P3_Debug')
    a=p.parse_args()
    out=ROOT/('build/p3-cubeide' if a.configuration=='P3_Debug' else 'build/gateway-cubeide' if a.configuration=='Gateway_Debug' else 'build/local-cubeide');out.mkdir(parents=True,exist_ok=True)
    started=time.time()
    command=[a.ide,'--launcher.suppressErrors','-nosplash','-application',
             'org.eclipse.cdt.managedbuilder.core.headlessbuild','-data',a.workspace,
             '-import',str(ROOT/'Software/firmware/stm32'),'-cleanBuild','smarthouse_bridge/'+a.configuration,'-no-indexer']
    result=subprocess.run(command,capture_output=True,text=True,errors='replace',timeout=240)
    log=result.stdout+'\n'+result.stderr
    (out/'headless-build.log').write_text(log,encoding='utf-8')
    errors=[line for line in log.splitlines() if re.search(r'\berror:|Unhandled option|Build Failed',line,re.I)]
    elf=ROOT/'Software/firmware/stm32'/a.configuration/('smarthouse_bridge_p3.elf' if a.configuration=='P3_Debug' else 'smarthouse_bridge_gateway.elf' if a.configuration=='Gateway_Debug' else 'smarthouse_bridge_local.elf')
    for line in log.splitlines():
        if any(s in line for s in ['Build Finished','Build Failed','Finished building target','text\t','error:','Unhandled option']):print(line)
    if result.returncode or errors or not elf.is_file() or elf.stat().st_mtime<started-2:
        print('CubeIDE check failed. Full log: build/p3-cubeide/headless-build.log')
        raise SystemExit(1)
    objects={(line.strip().strip(chr(34))).removeprefix('./') for line in (elf.parent/'objects.list').read_text().splitlines() if line.strip()}
    expected={'P3_Bench/p3_adc.o','P3_Bench/p3_pot.o','P3_Bench/p3_local.o','P3_Bench/p3_commission.o','P3_Bench/p3_protocol.o','P3_Bench/p3_runtime.o',
              'P3_Bench/p3_target.o','P3_Common/system_stm32f1xx.o','P3_Common/startup_stm32f103c8tx.o'}
    if a.configuration=='Gateway_Debug':
        fw=ROOT/'Software/firmware/stm32'
        expected={p.relative_to(fw).with_suffix('.o').as_posix() for p in [*(fw/'App').rglob('*.c'),*(fw/'Platform/STM32F103').glob('*.c')]}
        expected.update('Middlewares/FreeRTOS/'+n+'.o' for n in ['tasks','queue','list','portable/GCC/ARM_CM3/port'])
        expected.update('Gateway_Common/'+n+'.o' for n in ['system_stm32f1xx','startup_stm32f103c8tx','p3_protocol','p3_commission','p3_pot','p3_adc'])
    if objects!=expected:
        raise SystemExit('Unexpected source/object set in P3_Debug; do not flash this build')
    memory_report={}
    if a.configuration=='Gateway_Debug':
        arm=os.environ.get('ARM_GCC_BIN')
        suffix='.exe' if os.name=='nt' else ''
        size=Path(arm)/('arm-none-eabi-size'+suffix) if arm else shutil.which('arm-none-eabi-size')
        nm=Path(arm)/('arm-none-eabi-nm'+suffix) if arm else shutil.which('arm-none-eabi-nm')
        if not size or not nm: raise SystemExit('Set ARM_GCC_BIN for Gateway ELF memory/no-heap validation')
        usage=subprocess.check_output([str(size),str(elf)],text=True)
        text,data,bss=map(int,usage.splitlines()[1].split()[:3])
        if text+data>65536 or data+bss>18432: raise SystemExit('Gateway ELF exceeds Flash/RAM budget')
        symbols=subprocess.check_output([str(nm),'--defined-only',str(elf)],text=True)
        names={line.split()[-1] for line in symbols.splitlines() if line.split()}
        if names & {'malloc','free','_malloc_r','_free_r','_sbrk','pvPortMalloc','vPortFree'}:
            raise SystemExit('Unexpected heap linked in Gateway_Debug')
        if not {'SVC_Handler','PendSV_Handler','SysTick_Handler','shb_tasks_start','TIM2_IRQHandler'} <= names:
            raise SystemExit('Missing RTOS/PHY symbols')
        memory_report={'flash':text+data,'reserved_ram':data+bss,'ram_uncommitted':20480-data-bss,'elf_sha256':hashlib.sha256(elf.read_bytes()).hexdigest(),'heap_linked':False}
    (out/'report.json').write_text(json.dumps({'status':'CubeIDE '+a.configuration+' built; no hardware accessed',
        'memory':memory_report,'objects':sorted(objects),'configuration':'smarthouse_bridge/'+a.configuration,'artifact':elf.relative_to(ROOT).as_posix()},indent=2)+'\n',encoding='utf-8')
    print('CubeIDE import/build OK. No target connected or programmed.')
if __name__=='__main__':main()
