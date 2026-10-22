"""Regenerate consultation exports; never save/rewrite PCB or manufacturing files."""
from pathlib import Path
import hashlib
import json
import os
import shutil
import subprocess

ROOT = Path(__file__).resolve().parents[1]
KI = ROOT / 'hardware/kicad'
OUT = ROOT / 'hardware/exports/recovered-20260907'

def main():
    cli = os.environ.get('KICAD_CLI') or shutil.which('kicad-cli')
    if not cli:
        raise SystemExit('Definir KICAD_CLI o instalar kicad-cli en PATH (version verificada 10.0.6).')
    OUT.mkdir(parents=True, exist_ok=True)
    sch = KI / 'SHBRIDGE1.0.kicad_sch'
    pcb = KI / 'SHBRIDGE1.0.kicad_pcb'
    commands = [
        ['sch', 'export', 'netlist', '--format', 'kicadxml', '-o', OUT / 'netlist.xml', sch],
        ['sch', 'export', 'pdf', '-o', OUT / 'SHBRIDGE1.0.pdf', sch],
        ['sch', 'erc', '--format', 'json', '-o', OUT / 'erc.json', sch],
        ['pcb', 'drc', '--format', 'json', '--schematic-parity', '--refill-zones', '-o', OUT / 'drc.json', pcb],
    ]
    for args in commands:
        subprocess.run([str(cli), *[str(a) for a in args]], check=True)
    sources = sorted(p for p in KI.iterdir() if p.suffix in ['.kicad_sch', '.kicad_pcb', '.kicad_pro'])
    manifest = {str(p.relative_to(ROOT)).replace('\\', '/'): hashlib.sha256(p.read_bytes().replace(b'\r\n', b'\n')).hexdigest() for p in sources}
    (OUT / 'source-hashes.json').write_text(json.dumps(manifest, indent=2), encoding='utf-8')
    print('Exportaciones regeneradas; revisar ERC/DRC y PDF antes de declarar aceptacion.')

if __name__ == '__main__':
    main()
