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
    sources=[ROOT/'firmware/bench/p3'/n for n in ('p3_protocol.c','p3_commission.c')]
    sources+=[ROOT/'tests/firmware-p3/test_p3.c']
    exe=out/('test_p3.exe' if os.name=='nt' else 'test_p3')
    command=[a.cc,*a.cc_arg,'-std=c11','-O2','-Wall','-Wextra','-Werror','-Wpedantic',
             '-I',str(ROOT/'firmware/bench/p3'),*map(str,sources),'-o',str(exe)]
    subprocess.run(command,check=True)
    result=subprocess.run([str(exe)],text=True,capture_output=True,timeout=30)
    print(result.stdout,end='')
    if result.stderr: print(result.stderr,end='')
    result.check_returncode()
    capture_source=ROOT/'tests/firmware-p3/test_capture.c'
    capture_exe=out/('test_capture.exe' if os.name=='nt' else 'test_capture')
    capture_command=[a.cc,*a.cc_arg,'-std=c11','-O2','-Wall','-Wextra','-Werror','-Wpedantic',
        '-DSTM32F103xB','-I',str(ROOT/'firmware/bench/p3'),
        '-isystem',str(ROOT/'firmware/stm32/Drivers/CMSIS/Include'),
        '-isystem',str(ROOT/'firmware/stm32/Drivers/CMSIS/Device/ST/STM32F1xx/Include'),
        str(capture_source),*map(str,sources[:2]),'-o',str(capture_exe)]
    subprocess.run(capture_command,check=True)
    capture_result=subprocess.run([str(capture_exe)],text=True,capture_output=True,timeout=30)
    print(capture_result.stdout,end='')
    if capture_result.stderr: print(capture_result.stderr,end='')
    capture_result.check_returncode()
    local_source=ROOT/'tests/firmware-p3/test_local.c'
    local_impl=ROOT/'firmware/bench/p3/p3_local.c'
    local_exe=out/('test_local.exe' if os.name=='nt' else 'test_local')
    local_command=[a.cc,*a.cc_arg,'-std=c11','-O2','-Wall','-Wextra','-Werror','-Wpedantic',
        '-I',str(ROOT/'firmware/bench/p3'),*map(str,sources[:2]),str(local_impl),
        str(local_source),'-o',str(local_exe)]
    subprocess.run(local_command,check=True)
    local_result=subprocess.run([str(local_exe)],text=True,capture_output=True,timeout=30)
    print(local_result.stdout,end='')
    if local_result.stderr: print(local_result.stderr,end='')
    local_result.check_returncode()
    report={'local_output':local_result.stdout,'status':'native tests passed; no HIL','output':result.stdout,
            'capture_output':capture_result.stdout,
            'capture_limits':'Actual target ISR with register doubles; not a hardware peripheral/interrupt latency simulation',
            'compiler':subprocess.check_output([a.cc,*a.cc_arg,'--version'],text=True).splitlines()[0],
            'sources':{p.relative_to(ROOT).as_posix():hashlib.sha256(p.read_bytes()).hexdigest() for p in [*sources,capture_source,local_source,local_impl,ROOT/'firmware/bench/p3/p3_local.h',ROOT/'firmware/bench/p3/p3_target.c',ROOT/'firmware/bench/p3/p3.h',Path(__file__)]}}
    (out/'report.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
if __name__=='__main__': main()
