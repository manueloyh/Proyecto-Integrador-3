"""Verify recovered schematic/PCB connectivity and preservation using Python stdlib."""
from pathlib import Path
import hashlib
import json
import re
import sys
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[1]

def parse(text):
    tokens = iter(re.findall(r'\(|\)|"(?:\\.|[^"\\])*"|[^\s()]+', text))
    def read():
        result = []
        for token in tokens:
            if token == '(':
                result.append(read())
            elif token == ')':
                return result
            else:
                result.append(json.loads(token) if token.startswith('"') else token)
        return result
    return read()[0]

def children(node, tag):
    return [v for v in node if isinstance(v, list) and v and v[0] == tag]

def check(check_import=False):
    ki = ROOT / 'hardware/kicad'
    hashes = json.loads((ROOT / 'hardware/exports/recovered-20260907/source-hashes.json').read_text(encoding='utf-8'))
    for name, digest in hashes.items():
        current = hashlib.sha256((ROOT / name).read_bytes().replace(b'\r\n', b'\n')).hexdigest()
        if current != digest:
            raise ValueError(f'Exportacion desactualizada: {name}; ejecutar tools/export_hardware.py')
    sch = ET.parse(ROOT / 'hardware/exports/recovered-20260907/netlist.xml').getroot()
    components = {c.get('ref'): c for c in sch.find('components')}
    pcb = parse((ki / 'SHBRIDGE1.0.kicad_pcb').read_text(encoding='utf-8-sig'))
    expected = {}
    for net in sch.find('nets'):
        if net.get('name').startswith('unconnected-'):
            continue
        for node in net:
            expected[(node.get('ref'), node.get('pin'))] = net.get('name')
    actual = {}
    values = {}
    for footprint in children(pcb, 'footprint'):
        properties = {p[1]: p[2] for p in children(footprint, 'property')}
        ref = properties.get('Reference')
        values[ref] = properties.get('Value')
        if ref not in components:
            continue
        for pad in children(footprint, 'pad'):
            nets = children(pad, 'net')
            if nets and not nets[0][-1].startswith('unconnected-'):
                actual[(ref, pad[1])] = nets[0][-1]
    mismatches = [(ref, pin, net, actual.get((ref, pin)))
                  for (ref, pin), net in expected.items() if actual.get((ref, pin)) != net]
    extras = sorted(set(actual) - set(expected))
    if mismatches or extras:
        raise ValueError(f'Conectividad distinta: {mismatches}; pads extra={extras}')
    for ref, component in components.items():
        if component.findtext('value') != values.get(ref):
            raise ValueError(f'Valor distinto: {ref}: {component.findtext("value")} / {values.get(ref)}')
    pins = {'25': '/Inputs/IN_MCU1', '26': '/Inputs/IN_MCU2', '29': '/Inputs/IN_MCU3',
            '5': '/DALI Interface/DALI_TX', '35': '/DALI Interface/DALI_RX',
            '28': '/Inputs/KNX_SIM_RX'}
    for pin, net in pins.items():
        if expected.get(('U1', pin)) != net:
            raise ValueError(f'Pin de placa inesperado U1.{pin}')
    if components['R14'].findtext('value') != '3.9':
        raise ValueError('R14 no coincide con la revision seleccionada')
    source = (ki / 'SHBRIDGE1.0.kicad_sch').read_text(encoding='utf-8-sig')
    sheets = re.findall(r'\(property\s+"Sheetfile"\s+"([^"]+)"', source)
    if set(sheets) != {'01_Inputs.kicad_sch', '02_MCU.kicad_sch', '03_DALI_Interface.kicad_sch', '04_POWER.kicad_sch'}:
        raise ValueError(f'Jerarquia inesperada: {sheets}')
    manifest = json.loads((ROOT / 'resources/archive/import-manifest.json').read_text(encoding='utf-8'))
    protected = 0
    for record in manifest:
        name = record['destination']
        if check_import and (name.startswith('firmware/stm32/') or name.endswith(('.kicad_sch', '.kicad_pro'))):
            # Git normalizes text newlines; compare canonical LF digests for cross-platform checks.
            location = 'Software/' + name if name.startswith('firmware/stm32/') else name
            raw = (ROOT / location).read_bytes()
            expected_lf = record['sha256_lf']
            if hashlib.sha256(raw.replace(b'\r\n', b'\n')).hexdigest() != expected_lf:
                raise ValueError(f'Fuente importada modificada: {name}')
            protected += 1
    if (ROOT / 'hardware/kicad/04_DALI_PSU.kicad_sch').exists():
        raise ValueError('Hoja historica mezclada en revision activa')
    print(f'OK: {len(components)} componentes, {len(expected)} pads conectados y 4 hojas; exportaciones vigentes.')
    if check_import:
        print(f'Importacion: {protected} fuentes preservadas (normalizacion LF permitida).')
    print('Limite: comprueba archivos exportados; no acredita ERC/DRC actual, firmware en placa ni mediciones.')

if __name__ == '__main__':
    try:
        check(check_import="--check-import" in sys.argv)
    except (ValueError, OSError, ET.ParseError) as error:
        print(f'ERROR: {error}', file=sys.stderr)
        sys.exit(1)
