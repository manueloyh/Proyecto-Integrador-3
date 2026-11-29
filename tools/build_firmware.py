"""Build the received PA8 test without generated IDE makefiles or personal paths."""
from pathlib import Path
import hashlib
import json
import os
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
FW = ROOT / 'Software/firmware/stm32'
OUT = ROOT / 'build/stm32'
HAL_SOURCES = ['hal', 'hal_cortex', 'hal_dma', 'hal_exti', 'hal_flash', 'hal_flash_ex',
               'hal_gpio', 'hal_gpio_ex', 'hal_pwr', 'hal_rcc', 'hal_rcc_ex', 'hal_tim', 'hal_tim_ex']

def run(args):
    subprocess.run([str(a) for a in args], check=True)

def main():
    arm_bin = os.environ.get('ARM_GCC_BIN')
    compiler = (Path(arm_bin) / ('arm-none-eabi-gcc.exe' if os.name == 'nt' else 'arm-none-eabi-gcc')) if arm_bin else shutil.which('arm-none-eabi-gcc')
    if not compiler or not Path(compiler).is_file():
        raise RuntimeError('Definir ARM_GCC_BIN o incluir arm-none-eabi-gcc en PATH; consultar docs/firmware/entorno-y-compilacion.md')
    compiler = Path(compiler)
    suffix = '.exe' if os.name == 'nt' else ''
    size = compiler.parent / ('arm-none-eabi-size' + suffix)
    objcopy = compiler.parent / ('arm-none-eabi-objcopy' + suffix)
    OUT.mkdir(parents=True, exist_ok=True)
    includes = ['Core/Inc', 'Drivers/STM32F1xx_HAL_Driver/Inc', 'Drivers/STM32F1xx_HAL_Driver/Inc/Legacy',
                'Drivers/CMSIS/Device/ST/STM32F1xx/Include', 'Drivers/CMSIS/Include']
    base = ['-mcpu=cortex-m3', '-mthumb', '-mfloat-abi=soft', '-g3', '-O0',
            '-ffunction-sections', '-fdata-sections', '--specs=nano.specs']
    sources = sorted((FW / 'Core/Src').glob('*.c'))
    sources += [FW / 'Drivers/STM32F1xx_HAL_Driver/Src' / ('stm32f1xx_' + name + '.c') for name in HAL_SOURCES]
    sources += [FW / 'Core/Startup/startup_stm32f103c8tx.s']
    objects = []
    for source in sources:
        obj = OUT / source.relative_to(FW).with_suffix('.o')
        obj.parent.mkdir(parents=True, exist_ok=True)
        args = [compiler, *base]
        if source.suffix != '.c':
            args += ['-x', 'assembler-with-cpp']
        args += ['-c', source, '-o', obj]
        if source.suffix == '.c':
            args += ['-std=gnu11', '-DDEBUG', '-DUSE_HAL_DRIVER', '-DSTM32F103xB', '-Wall', '-fstack-usage']
            for include in includes:
                args += ['-I', FW / include]
        run(args)
        objects.append(obj)
    elf = OUT / 'smarthouse_bridge.elf'
    run([compiler, *base, *objects, '-T', FW / 'STM32F103C8TX_FLASH.ld', '--specs=nosys.specs',
         '-Wl,--gc-sections', '-Wl,-Map=' + str(OUT / 'smarthouse_bridge.map'),
         '-Wl,--start-group', '-lc', '-lm', '-Wl,--end-group', '-o', elf])
    run([objcopy, '-O', 'ihex', elf, OUT / 'smarthouse_bridge.hex'])
    run([objcopy, '-O', 'binary', elf, OUT / 'smarthouse_bridge.bin'])
    version = subprocess.check_output([str(compiler), '--version'], text=True).splitlines()[0]
    memory = subprocess.check_output([str(size), str(elf)], text=True)
    report = {'compiler': version, 'target': 'STM32F103C8T6', 'flash_bytes': 65536, 'ram_bytes': 20480,
              'elf_sha256': hashlib.sha256(elf.read_bytes()).hexdigest(), 'size_output': memory,
              'sources': {str(s.relative_to(ROOT)).replace('\\', '/'): hashlib.sha256(s.read_bytes()).hexdigest() for s in sources},
              'status': 'Compilado; no programado ni probado electricamente.'}
    (OUT / 'build-report.json').write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
    print(memory)
    print('Build OK. La prueba recibida genera PWM continuo; no es un gateway ni una trama DALI.')

if __name__ == '__main__':
    try:
        main()
    except (OSError, RuntimeError, subprocess.CalledProcessError) as error:
        print(f'ERROR: {error}', file=sys.stderr)
        sys.exit(1)
