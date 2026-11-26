"""Export KiCad figures for the report without saving schematic or PCB sources."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
from tempfile import TemporaryDirectory

from PIL import Image, ImageChops
from pypdf import PdfReader, PdfWriter, Transformation
from pypdf.generic import ContentStream, FloatObject, RectangleObject

ROOT = Path(__file__).resolve().parents[1]
SOURCES = ROOT / 'hardware/kicad'
OUT = ROOT / 'informe/figuras/kicad'
WORK = ROOT / 'informe/build/kicad-export'
BLUEPILL_MODEL = 'YAAJ_BluePill_PinSockets_V_SWD_cp.wrl'
BLUEPILL_MODEL_BLOCK = re.compile(
    r'^\t\t\(model "\$\{KIPRJMOD\}/libs/models/STM32_Blue_Pill/'
    r'(?P<name>YAAJ_BluePill_[^"\n]+\.wrl)"[^\n]*\n.*?^\t\t\)\n',
    re.MULTILINE | re.DOTALL,
)


def run(command):
    subprocess.run(list(map(str, command)), check=True)


def source_hashes():
    return {p.relative_to(ROOT).as_posix(): hashlib.sha256(p.read_bytes()).hexdigest()
            for p in sorted(SOURCES.iterdir())
            if p.suffix in ('.kicad_sch', '.kicad_pcb', '.kicad_pro')}


def crop_pdf(source, page_number, target, renderer):
    """Remove white page margins; retain all drawn content as PDF vectors."""
    preview = WORK / target.stem
    run([renderer, '-f', page_number, '-l', page_number, '-r', '110',
         '-singlefile', '-png', source, preview])
    with Image.open(preview.with_suffix('.png')) as image:
        rgb = image.convert('RGB')
        difference = ImageChops.difference(rgb, Image.new('RGB', rgb.size, 'white'))
        bounds = difference.convert('L').point(lambda value: 255 if value > 12 else 0).getbbox()
        if bounds is None:
            raise RuntimeError(f'Empty figure: {source}, page {page_number}')
        pixels_w, pixels_h = rgb.size
    page = PdfReader(source).pages[page_number - 1]
    width, height = float(page.mediabox.width), float(page.mediabox.height)
    x0, y0, x1, y1 = bounds
    margin = 6  # PDF points, approximately 2 mm around all visible content.
    left, right = max(0, x0 * width / pixels_w - margin), min(width, x1 * width / pixels_w + margin)
    bottom, top = max(0, height - y1 * height / pixels_h - margin), min(height, height - y0 * height / pixels_h + margin)
    writer = PdfWriter()
    cropped = writer.add_page(page)
    cropped.add_transformation(Transformation().translate(-left, -bottom))
    cropped.mediabox = RectangleObject((0, 0, right - left, top - bottom))
    cropped.cropbox = RectangleObject(cropped.mediabox)
    writer.add_metadata({'/Title': target.stem, '/Subject': 'SHBRIDGE1.0; KiCad report export'})
    with target.open('wb') as stream:
        writer.write(stream)
    return {'page': page_number, 'crop_points': [left, bottom, right, top]}


def render_board(cli, board):
    """Plot one Bluepill variant from a temporary PCB copy."""
    source = board.read_text(encoding='utf-8')
    models = list(BLUEPILL_MODEL_BLOCK.finditer(source))
    selected = [model for model in models if model['name'] == BLUEPILL_MODEL]
    if len(selected) != 1 or len(models) != source.count('libs/models/STM32_Blue_Pill/'):
        raise RuntimeError('Unexpected Bluepill model entries; review the render selection')
    model_file = board.parent / 'libs/models/STM32_Blue_Pill' / BLUEPILL_MODEL
    if not model_file.is_file():
        raise RuntimeError(f'Missing {BLUEPILL_MODEL}; restore it with tools/restore_bluepill_models.py')

    # Resolve project-relative paths from the original PCB directory.
    filtered = BLUEPILL_MODEL_BLOCK.sub(
        lambda model: model[0] if model['name'] == BLUEPILL_MODEL else '', source
    ).replace('${KIPRJMOD}', board.parent.as_posix())
    with TemporaryDirectory(prefix='render-', dir=WORK) as directory:
        render_pcb = Path(directory) / board.name
        render_pcb.write_text(filtered, encoding='utf-8')
        shutil.copyfile(board.with_suffix('.kicad_pro'), render_pcb.with_suffix('.kicad_pro'))
        staged = render_pcb.with_suffix('.png')
        run([cli, 'pcb', 'render', '--width', '1800', '--height', '1200',
             '--quality', 'high', '--background', 'transparent', '--side', 'top',
             '-o', staged, render_pcb])
        with Image.open(staged) as image:
            image.verify()
        with Image.open(staged) as image:
            bounds = image.getchannel('A').getbbox()
            if bounds is None:
                raise RuntimeError('Empty 3D render')
            left, top, right, bottom = bounds
            margin = 32
            cropped = image.crop((left - margin, top - margin, right + margin, bottom + margin))
            cropped.save(OUT / 'pcb-3d.png')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--kicad-cli', default=os.environ.get('KICAD_CLI') or shutil.which('kicad-cli'))
    parser.add_argument('--pdftoppm', default=shutil.which('pdftoppm'))
    parser.add_argument('--render-3d', action='store_true', help='Regenerate the slower 3D PNG as well')
    args = parser.parse_args()
    if not args.kicad_cli or not args.pdftoppm:
        parser.error('Specify --kicad-cli and --pdftoppm, or add both executables to PATH')
    OUT.mkdir(parents=True, exist_ok=True)
    WORK.mkdir(parents=True, exist_ok=True)
    before = source_hashes()
    schematic, board = SOURCES / 'SHBRIDGE1.0.kicad_sch', SOURCES / 'SHBRIDGE1.0.kicad_pcb'
    combined = WORK / 'esquematicos.pdf'
    run([args.kicad_cli, 'sch', 'export', 'pdf', '--exclude-drawing-sheet',
         '--no-background-color', '--exclude-pdf-property-popups',
         '--exclude-pdf-hierarchical-links', '-o', combined, schematic])
    if len(PdfReader(combined).pages) != 5:
        raise RuntimeError('Unexpected schematic hierarchy; review the sheet mapping before exporting')
    figures = {}
    for number, name in enumerate(('entradas', 'mcu', 'dali', 'fuente'), start=2):
        target = OUT / f'esquema-{name}.pdf'
        figures[target.name] = crop_pdf(combined, number, target, args.pdftoppm)
    for side, copper, silk in (('superior', 'F.Cu', 'F.Silkscreen'),
                               ('inferior', 'B.Cu', 'B.Silkscreen')):
        raw = WORK / f'pcb-{side}-centrado.pdf'
        parts = []
        for layer in (copper, silk):
            part = WORK / f'pcb-{side}-{layer}.pdf'
            command = [args.kicad_cli, 'pcb', 'export', 'pdf', '--mode-single', '--scale', '0',
                       '--layers', layer + ',Edge.Cuts', '--black-and-white', '--exclude-value',
                       '--no-property-popups', '--check-zones', '-o', part, board]
            if side == 'inferior':
                command.insert(4, '--mirror')
            run(command)
            parts.append(PdfReader(part))
        composite = PdfWriter()
        page = composite.add_page(parts[0].pages[0])
        content = ContentStream(page.get_contents(), composite)
        # Gray copper under black silkscreen keeps references readable on zones.
        # Only PDF colors change; coordinates, text and copper geometry remain.
        for operands, operator in content.operations:
            if operator in (b'rg', b'RG', b'g', b'G') and all(float(x) == 0 for x in operands):
                operands[:] = [FloatObject(0.72) for _ in operands]
        page.replace_contents(content)
        page.merge_page(parts[1].pages[0])
        with raw.open('wb') as stream:
            composite.write(stream)
        target = OUT / f'pcb-{side}.pdf'
        figures[target.name] = dict(crop_pdf(raw, 1, target, args.pdftoppm), layers=copper + ',' + silk + ',Edge.Cuts',
                                    appearance='gray copper; black silkscreen',
                                    mirrored=side == 'inferior')
    if args.render_3d:
        render_board(args.kicad_cli, board)
    render = OUT / 'pcb-3d.png'
    if render.exists():
        figures[render.name] = {'sha256': hashlib.sha256(render.read_bytes()).hexdigest(),
                                'kind': 'KiCad 3D render; installed assembly not verified',
                                'view': 'orthographic top'}
    if source_hashes() != before:
        raise RuntimeError('KiCad sources changed during export; review before using these figures')
    manifest = {'kicad': subprocess.check_output([args.kicad_cli, 'version'], text=True).strip(),
                'source_sha256': before, 'figures': figures,
                'limits': 'Design views, not assembly photographs or new electrical verification.'}
    (OUT / 'procedencia.json').write_text(json.dumps(manifest, indent=2) + '\n', encoding='utf-8')
    print(f'Exported {len(figures)} report figures; source hashes unchanged.')


if __name__ == '__main__':
    main()
