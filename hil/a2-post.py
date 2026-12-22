"""Offline only. Compare the original double read with a local before-* backup."""
import argparse
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'HS-release'))
from firmware_only import HERE, SIZE, START, STOP, current_ok, expected, need, original, plan, sha


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folder', type=Path, help='Directory containing flash.bin and SHA256SUMS.txt')
    folder = parser.parse_args().folder
    ref = original()
    before = (folder / 'flash.bin').read_bytes()
    manifest = (folder / 'SHA256SUMS.txt').read_text(encoding='ascii').split()
    need(manifest == [sha(before), 'flash.bin'], 'pre-write backup checksum failed')
    current_ok(before, ref)
    image = (HERE / 'A2-HS.bin').read_bytes()
    end = plan('A2-HS', image, ref)

    print('Original backup vs pre-write backup, changed bytes by partition')
    bounds = [0, 0xe000, START, STOP, 0x378000, 0x3e9000, 0x3f1000, 0x3f3000, 0x3f8000, SIZE]
    names = ['Boot2', 'tables', 'FW', 'mfg', 'media', 'PSM', 'KEY', 'DATA', 'factory']
    for name, left, right in zip(names, bounds[:-1], bounds[1:], strict=True):
        print(name, sum(x != y for x, y in zip(ref[left:right], before[left:right])))
    print('Expected pre-boot SHA256 (simulation only)', sha(expected(before, image, end)))
    print('Bytes outside erase window', START + SIZE - end)


if __name__ == '__main__':
    main()
