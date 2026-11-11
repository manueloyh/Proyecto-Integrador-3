"""Read the P3 mailbox or explicitly request one operation over ST-Link SWD.
Never erases/programs MCU Flash or alters Option Bytes. An assign action asks
P3 firmware to change the DALI gear short address (one physical gear only).
"""
import argparse
import json
import os
from pathlib import Path
import shutil
import struct
import subprocess
import tempfile
import time
import uuid

ROOT=Path(__file__).resolve().parents[1]
ADDRESS=0x20000000
FIELDS=('magic version command state result last_tx last_rx frames answers '
        'present_lo present_hi random_address old_short new_short verified elapsed_ms '
        'dma_errors rx_errors clock_hz device_id flash_kib run_id').split()
STATES=['BOOT','WAITING','BUSY','DONE','FAILED','CLOCK_FAULT']
RESULTS=['NOT_RUN','OK','NO_REPLY','BAD_REPLY','IO_ERROR','DEADLINE','VERIFY_FAILED','MULTIPLE','BAD_COMMAND']
ACTIONS={'scan':1,'assign0':2,'assign1':3,'verify0':4,'verify1':5}

def parse_mailbox(data):
    if len(data)!=4*len(FIELDS): raise ValueError('Mailbox length mismatch')
    result=dict(zip(FIELDS,struct.unpack('<'+'I'*len(FIELDS),data)))
    if result['magic']!=0x50334431 or result['version']!=1:
        raise ValueError('P3 firmware signature absent; no command will be written')
    if result['state']>=len(STATES) or result['result']>=len(RESULTS):
        raise ValueError('Invalid P3 mailbox state/result')
    result['state_name']=STATES[result['state']]
    result['result_name']=RESULTS[result['result']]
    result['addresses']=[i for i in range(64) if result['present_lo' if i<32 else 'present_hi'] & (1<<(i%32))]
    return result

def find_programmer(explicit):
    candidate=explicit or os.environ.get('STM32_PROGRAMMER_CLI') or shutil.which('STM32_Programmer_CLI')
    if candidate and Path(candidate).is_file(): return str(Path(candidate))
    if not candidate and os.name=='nt':
        base=Path(os.environ.get('SystemDrive','C:')+'/ST')
        matches=sorted(base.glob('STM32CubeIDE_*/STM32CubeIDE/plugins/com.st.stm32cube.ide.mcu.externaltools.cubeprogrammer.win32_*/tools/bin/STM32_Programmer_CLI.exe'),reverse=True)
        if matches: return str(matches[0])
    raise ValueError('Specify --programmer or STM32_PROGRAMMER_CLI')

def cli(programmer,serial,*args):
    connection=['-c','port=SWD','mode=HOTPLUG','freq=1000']
    if serial: connection+=['sn='+serial]
    process=subprocess.run([programmer,*connection,*map(str,args)],capture_output=True,text=True,errors='replace',timeout=30)
    if process.returncode:
        raise RuntimeError(process.stdout+'\n'+process.stderr)
    return process.stdout+'\n'+process.stderr

def read_status(programmer,serial):
    with tempfile.TemporaryDirectory(prefix='shbridge-p3-') as directory:
        dump=Path(directory)/'mailbox.bin'
        output=cli(programmer,serial,'-u',hex(ADDRESS),str(4*len(FIELDS)),dump)
        if not dump.is_file(): raise RuntimeError(output+'\nNo mailbox file returned')
        status=parse_mailbox(dump.read_bytes())
    return status,output

def validate_action(status,action,one_driver):
    if status['state'] not in (1,3,4): raise ValueError('P3 is not idle; no command written')
    if status['command']: raise ValueError('A request is already pending; no command written')
    if status['clock_hz']!=8000000: raise ValueError('P3 clock is not initialized at 8 MHz')
    if action.startswith('assign') and not one_driver:
        raise ValueError('An assign action requires --one-driver after physically isolating one gear')
    return 0xc0de0000 | ACTIONS[action]

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--programmer')
    parser.add_argument('--serial',help='ST-Link serial; connect only the intended debugger/target')
    parser.add_argument('--action',choices=ACTIONS)
    parser.add_argument('--one-driver',action='store_true',help='Operator states that only one physical DALI gear is connected')
    args=parser.parse_args()
    programmer=find_programmer(args.programmer)
    status,output=read_status(programmer,args.serial)
    print(json.dumps(status,indent=2))
    folder=ROOT/'build/p3-session'; folder.mkdir(parents=True,exist_ok=True)
    prefix=folder/uuid.uuid4().hex
    prefix.with_suffix('.json').write_text(json.dumps(status,indent=2)+'\n',encoding='utf-8')
    prefix.with_suffix('.log').write_text(output,encoding='utf-8')
    if args.action:
        command=validate_action(status,args.action,args.one_driver)
        result=cli(programmer,args.serial,'-w32',hex(ADDRESS+8),hex(command))
        prefix.with_suffix('.request.log').write_text(result,encoding='utf-8')
        expected=(status['run_id']+1)&0xffffffff
        for _ in range(5):
            observed,log=read_status(programmer,args.serial)
            if observed['run_id']==expected:
                prefix.with_suffix('.ack.json').write_text(json.dumps(observed,indent=2)+'\n',encoding='utf-8')
                print('Operacion iniciada, run_id='+str(expected)+'. Consultar status para el resultado final.')
                break
            if observed['run_id']!=status['run_id']:
                raise RuntimeError('Unexpected run_id/reset: result uncertain; do not replay automatically')
            time.sleep(0.2)
        else:
            raise RuntimeError('Request was not acknowledged; do not infer success or replay automatically')
    elif status['state']==3 and status['frames']==64 and not status['answers']:
        print('Scan completado sin respuestas. No demuestra ausencia fisica de drivers.')
    if not args.action and status['state']==4: raise SystemExit(2)
if __name__=='__main__':
    try: main()
    except (OSError,ValueError,RuntimeError,subprocess.SubprocessError) as error:
        raise SystemExit(str(error)) from error
