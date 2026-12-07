#!/usr/bin/env python3
"""MISST: back up the radio's calibration over the programming cable. Reads only; nothing on the radio changes.

    python tools/cal_backup.py --port COM3
    python tools/cal_backup.py --port COM3 -o firmware/backups/my-cal.bin

The calibration is 640 bytes in the external flash at 0xF000-0xF27F (docs/RE-NOTES.md, "Calibration"). It is
read twice; the file is written only if both reads agree, every row arrived, and the radio's CRC matches. Keep the
file private (it belongs to your radio, not to this repository: firmware/ is git-ignored). Nothing writes it back
yet. The radio must run a MISST build with `cal` (2026-12-07 on). Stop radiomon.py, CHIRP or a flasher first.
"""
import argparse
import os
import sys
import time

from radio_update import Link

START, END, ROW = 0xF000, 0xF280, 32


def crc16(data):
    c = 0
    for b in data:
        c ^= b << 8
        for _ in range(8):
            c = (c << 1 ^ 0x1021 if c & 0x8000 else c << 1) & 0xFFFF
    return c


def read_once(link, timeout=5.0):
    """640 bytes, or raises ValueError saying what was wrong."""
    link.send('!cal')
    rows, crc, end = {}, None, time.time() + timeout
    while time.time() < end:
        l = link.recv(0.5)
        if l is None:
            continue
        if l.startswith('@err'):
            raise ValueError('the radio refused: %s (is it a MISST build with "cal"?)' % l)
        if l.startswith('@cal '):
            _, a, h = l.split(' ')
            rows[int(a, 16)] = bytes.fromhex(h)
        elif l.startswith('@calcrc '):
            crc = int(l.split(' ')[1], 16)
        elif l == '@ok' and crc is not None:
            break
    want = range(START, END, ROW)
    missing = [a for a in want if a not in rows or len(rows[a]) != ROW]
    if crc is None or missing:
        raise ValueError('incomplete answer (%d rows missing%s)' % (len(missing), ', no CRC' if crc is None else ''))
    data = b''.join(rows[a] for a in want)
    if crc16(data) != crc:
        raise ValueError('CRC mismatch: bytes damaged on the cable')
    return data


def check(data):
    """Warnings about data that doesn't look like a calibration."""
    if data == b'\xff' * len(data):
        return 'all FF: the area looks erased'
    if data == b'\x00' * len(data):
        return 'all zero'
    return None


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument('--port', required=True)
    ap.add_argument('-o', '--out', help='file to write (default firmware/backups/calibration-DATE.bin)')
    a = ap.parse_args()
    out = a.out or os.path.join('firmware', 'backups', time.strftime('calibration-%Y%m%d-%H%M%S.bin'))
    try:
        link = Link(a.port)
        first, second = read_once(link), read_once(link)
    except ValueError as e:
        print('Not done:', e)
        return 1
    if first != second:
        print('Not done: two reads differ; try again')
        return 1
    warn = check(first)
    if warn:
        print('Not done:', warn)
        return 1
    os.makedirs(os.path.dirname(out) or '.', exist_ok=True)
    if os.path.exists(out):
        print('Not done: %s exists already' % out)
        return 1
    with open(out, 'wb') as f:
        f.write(first)
    print('Saved %d bytes to %s (CRC %04X). Keep a copy somewhere safe, off the PC too.' % (len(first), out, crc16(first)))
    return 0


if __name__ == '__main__':
    sys.exit(main())
