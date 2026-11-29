"""Compile and run native P3 tests. No MCU, bus or USB access."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
ROOT=Path(__file__).resolve().parents[1]

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--cc',default=os.environ.get('HOST_CC','cc'))
    p.add_argument('--cc-arg',action='append',default=[])
    a=p.parse_args()
    out=ROOT/'build/p3-tests'; out.mkdir(parents=True,exist_ok=True)
    sources=[ROOT/'Software/firmware/bench/p3'/n for n in ('p3_protocol.c','p3_commission.c')]
    sources+=[ROOT/'tests/firmware-p3/test_p3.c']
    exe=out/('test_p3.exe' if os.name=='nt' else 'test_p3')
    command=[a.cc,*a.cc_arg,'-std=c11','-O2','-Wall','-Wextra','-Werror','-Wpedantic',
             '-I',str(ROOT/'Software/firmware/bench/p3'),*map(str,sources),'-o',str(exe)]
    subprocess.run(command,check=True)
    result=subprocess.run([str(exe)],text=True,capture_output=True,timeout=30)
    print(result.stdout,end='')
    if result.stderr: print(result.stderr,end='')
    result.check_returncode()
    capture_source=ROOT/'tests/firmware-p3/test_capture.c'
    capture_exe=out/('test_capture.exe' if os.name=='nt' else 'test_capture')
    capture_command=[a.cc,*a.cc_arg,'-std=c11','-O2','-Wall','-Wextra','-Werror','-Wpedantic',
        '-DSTM32F103xB','-I',str(ROOT/'Software/firmware/bench/p3'),
        '-isystem',str(ROOT/'Software/firmware/stm32/Drivers/CMSIS/Include'),
        '-isystem',str(ROOT/'Software/firmware/stm32/Drivers/CMSIS/Device/ST/STM32F1xx/Include'),
        str(capture_source),*map(str,sources[:2]),'-o',str(capture_exe)]
    subprocess.run(capture_command,check=True)
    capture_result=subprocess.run([str(capture_exe)],text=True,capture_output=True,timeout=30)
    print(capture_result.stdout,end='')
    if capture_result.stderr: print(capture_result.stderr,end='')
    capture_result.check_returncode()
    local_source=ROOT/'tests/firmware-p3/test_local.c'
    local_impl=ROOT/'Software/firmware/bench/p3/p3_local.c'
    pot_impl=ROOT/'Software/firmware/bench/p3/p3_pot.c'
    local_exe=out/('test_local.exe' if os.name=='nt' else 'test_local')
    local_command=[a.cc,*a.cc_arg,'-std=c11','-O2','-Wall','-Wextra','-Werror','-Wpedantic',
        '-I',str(ROOT/'Software/firmware/bench/p3'),*map(str,sources[:2]),str(local_impl),str(pot_impl),
        str(local_source),'-o',str(local_exe)]
    subprocess.run(local_command,check=True)
    local_result=subprocess.run([str(local_exe)],text=True,capture_output=True,timeout=30)
    print(local_result.stdout,end='')
    if local_result.stderr: print(local_result.stderr,end='')
    local_result.check_returncode()
    pot_source=ROOT/'tests/firmware-p3/test_pot.c'
    pot_exe=out/('test_pot.exe' if os.name=='nt' else 'test_pot')
    pot_command=[a.cc,*a.cc_arg,'-std=c11','-O2','-Wall','-Wextra','-Werror','-Wpedantic',
        '-I',str(ROOT/'Software/firmware/bench/p3'),str(pot_impl),str(pot_source),'-o',str(pot_exe)]
    subprocess.run(pot_command,check=True)
    pot_result=subprocess.run([str(pot_exe)],text=True,capture_output=True,timeout=30)
    print(pot_result.stdout,end='')
    if pot_result.stderr: print(pot_result.stderr,end='')
    pot_result.check_returncode()
    adc_source=ROOT/'tests/firmware-p3/test_adc.c'
    adc_impl=ROOT/'Software/firmware/bench/p3/p3_adc.c'
    adc_exe=out/('test_adc.exe' if os.name=='nt' else 'test_adc')
    adc_command=[a.cc,*a.cc_arg,'-std=c11','-O2','-Wall','-Wextra','-Werror','-Wpedantic',
        '-DSTM32F103xB','-I',str(ROOT/'Software/firmware/bench/p3'),
        '-isystem',str(ROOT/'Software/firmware/stm32/Drivers/CMSIS/Include'),
        '-isystem',str(ROOT/'Software/firmware/stm32/Drivers/CMSIS/Device/ST/STM32F1xx/Include'),
        str(adc_source),str(pot_impl),'-o',str(adc_exe)]
    subprocess.run(adc_command,check=True)
    adc_result=subprocess.run([str(adc_exe)],text=True,capture_output=True,timeout=30)
    print(adc_result.stdout,end='')
    if adc_result.stderr: print(adc_result.stderr,end='')
    adc_result.check_returncode()
    fade_source=ROOT/'tests/firmware-p3/test_fade.c'
    fade_exe=out/('test_fade.exe' if os.name=='nt' else 'test_fade')
    fade_command=[a.cc,*a.cc_arg,'-std=c11','-O2','-Wall','-Wextra','-Werror','-Wpedantic',
        '-I',str(ROOT/'Software/firmware/bench/p3'),*map(str,sources[:2]),str(fade_source),'-o',str(fade_exe)]
    subprocess.run(fade_command,check=True)
    fade_result=subprocess.run([str(fade_exe)],text=True,capture_output=True,timeout=30)
    print(fade_result.stdout,end='')
    if fade_result.stderr: print(fade_result.stderr,end='')
    fade_result.check_returncode()
    report={'fade_output':fade_result.stdout,'adc_output':adc_result.stdout,'pot_output':pot_result.stdout,'local_output':local_result.stdout,'status':'native tests passed; no HIL','output':result.stdout,
            'capture_output':capture_result.stdout,
            'capture_limits':'Actual target ISR with register doubles; not a hardware peripheral/interrupt latency simulation',
            'compiler':subprocess.check_output([a.cc,*a.cc_arg,'--version'],text=True).splitlines()[0],
            'sources':{p.relative_to(ROOT).as_posix():hashlib.sha256(p.read_bytes()).hexdigest() for p in [*sources,fade_source,adc_source,adc_impl,ROOT/'Software/firmware/bench/p3/p3_adc.h',capture_source,local_source,local_impl,pot_impl,pot_source,ROOT/'Software/firmware/bench/p3/p3_pot.h',ROOT/'Software/firmware/bench/p3/p3_local.h',ROOT/'Software/firmware/bench/p3/p3_target.c',ROOT/'Software/firmware/bench/p3/p3.h',Path(__file__)]}}
    (out/'report.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
if __name__=='__main__': main()
