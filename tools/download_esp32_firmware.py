"""Download the pinned official MicroPython image and verify its size and SHA256."""
import argparse
import hashlib
from pathlib import Path
import urllib.request

NAME = "ESP32_GENERIC-20250911-v1.26.1.bin"
URL = "https://micropython.org/resources/firmware/" + NAME
SHA256 = "6b5272b6edd15fc4d1627ec559a27a5d5a7b86e5ea7f8013941eb10c877edd4e"
SIZE = 1734416


def download(directory: Path):
    directory.mkdir(parents=True, exist_ok=True)
    target = directory / NAME
    if target.is_file():
        data = target.read_bytes()
        if len(data) == SIZE and hashlib.sha256(data).hexdigest() == SHA256:
            print(f"Firmware verificado: {target}")
            return
    with urllib.request.urlopen(URL, timeout=30) as response:
        data = response.read(SIZE + 1)
    if len(data) != SIZE or hashlib.sha256(data).hexdigest() != SHA256:
        raise RuntimeError("La descarga no coincide con el firmware previsto. Revisar antes de grabar.")
    target.write_bytes(data)
    print(f"Firmware descargado y verificado: {target}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output-dir", type=Path, default=Path.cwd())
    download(parser.parse_args().output_dir)
