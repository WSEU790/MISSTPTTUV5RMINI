#!/usr/bin/env python3
"""MISST: tools/cal_backup.py against a pretend radio: a good backup, and each way it must refuse.
    python tests/cal_backup_host.py
"""
import os
import sys
import tempfile

sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..', 'tools'))
import cal_backup as C  # noqa: E402

CAL = bytes((i * 37 + 11) & 255 for i in range(640))
bad = 0


def check(ok, what):
    global bad
    bad += not ok
    print(('ok    ' if ok else 'FAIL  ') + what)


class Fake:
    """Answers !cal like the radio; spoil(n, lines) can damage the n-th answer."""
    def __init__(self, data=CAL, spoil=None):
        self.data, self.spoil, self.n, self.out = data, spoil, 0, []

    def send(self, line):
        assert line == '!cal'
        lines = ['@cal %04X %s' % (0xF000 + i, self.data[i:i + 32].hex().upper()) for i in range(0, 640, 32)]
        lines += ['@calcrc %04X' % C.crc16(self.data), '@ok']
        if self.spoil:
            lines = self.spoil(self.n, lines)
        self.n += 1
        self.out += lines

    def recv(self, timeout):
        return self.out.pop(0) if self.out else None


def run(fake, out):
    C.Link = lambda port: fake
    sys.argv = ['cal_backup.py', '--port', 'X', '-o', out]
    return C.main()


check(C.crc16(CAL) == 0x1F5A, 'CRC as the radio computes it in the emulator (1F5A, tests/cal_emu.mjs)')
with tempfile.TemporaryDirectory() as d:
    f = os.path.join(d, 'cal.bin')
    check(run(Fake(), f) == 0 and open(f, 'rb').read() == CAL, 'a good backup is saved, 640 bytes, equal')
    check(run(Fake(), f) == 1, 'an existing file is not overwritten')
    cases = {
        'a missing row': lambda n, l: l[:3] + l[4:],
        'a damaged byte': lambda n, l: [l[0][:12] + ('0' if l[0][12] != '0' else '1') + l[0][13:]] + l[1:],
        'no CRC line': lambda n, l: [x for x in l if not x.startswith('@calcrc')],
        'two reads that differ': lambda n, l: l if n == 0 else [l[0][:-2] + '00'] + l[1:-2] +
                                     ['@calcrc %04X' % C.crc16(bytes.fromhex(l[0][-64:-2] + '00') + CAL[32:])] + l[-1:],
        'an older build without cal': lambda n, l: ['@err ? (ping state)'],
    }
    for name, spoil in cases.items():
        g = os.path.join(d, name.replace(' ', '_') + '.bin')
        check(run(Fake(spoil=spoil), g) == 1 and not os.path.exists(g), 'refused: ' + name)
    g = os.path.join(d, 'ff.bin')
    check(run(Fake(data=b'\xff' * 640), g) == 1 and not os.path.exists(g), 'refused: an erased (all FF) area')
print('%d FAILED' % bad if bad else 'cal_backup_host: all passed')
sys.exit(1 if bad else 0)
