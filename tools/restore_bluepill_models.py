"""Restore only the six already-referenced WRLs; no board edits or other folders."""
from pathlib import Path, PurePosixPath
import argparse
import hashlib
import io
import json
import unicodedata
import zipfile

ROOT = Path(__file__).resolve().parents[1]
MANIFEST = ROOT / 'resources/archive/import-20261022/bluepill-models.json'
DEST = ROOT / 'hardware/kicad/libs/models/STM32_Blue_Pill'


def digest(path):
    value = hashlib.sha256()
    with path.open('rb') as stream:
        while chunk := stream.read(1024 * 1024):
            value.update(chunk)
    return value.hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source_zip', type=Path)
    args = parser.parse_args()
    manifest = json.loads(MANIFEST.read_text(encoding='utf-8'))
    if digest(args.source_zip) != manifest['source_sha256']:
        raise SystemExit('El ZIP no coincide con el origen catalogado; no se extrae nada.')
    DEST.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(args.source_zip) as outer:
        for item in manifest['models']:
            normalized = unicodedata.normalize('NFKD', item['archive_member']).encode('ascii', 'ignore').decode().lower()
            if 'embebid' in normalized:
                raise SystemExit('Miembro excluido por la politica de importacion.')
            name = item['model_member']
            if PurePosixPath(name).name != name or not name.endswith('.wrl'):
                raise SystemExit('Nombre de modelo inesperado.')
            target = DEST / name
            if target.exists():
                if digest(target) != item['sha256']:
                    raise SystemExit(f'Modelo local distinto, conservado sin sobrescribir: {name}')
                print(f'OK existente: {name}')
                continue
            nested_bytes = outer.read(item['archive_member'])
            if hashlib.sha256(nested_bytes).hexdigest() != item['nested_zip_sha256']:
                raise SystemExit('ZIP anidado distinto del catalogado.')
            with zipfile.ZipFile(io.BytesIO(nested_bytes)) as nested:
                data = nested.read(name)
            if len(data) != item['bytes'] or hashlib.sha256(data).hexdigest() != item['sha256']:
                raise SystemExit('Modelo distinto del catalogado.')
            target.write_bytes(data)
            print(f'Restaurado: {name}')
    print('Modelos disponibles localmente; no acredita validacion mecanica.')


if __name__ == '__main__':
    main()
