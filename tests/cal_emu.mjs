// MISST: the "cal" command (calibration backup, read only) in the built image in the emulator. An external flash
// with a known pattern at 0xF000-0xF27F goes in; the 20 rows and the CRC must come back the same.
//   node tests/cal_emu.mjs
import { spawn } from 'node:child_process';
import { existsSync, mkdirSync, writeFileSync } from 'node:fs';
import { createInterface } from 'node:readline';
import { LineLink } from '../web/lib/remote.js';

const tools = '../toolchain/pi32v2-llvm/pi32v2-llvm-23.1.6-2-windows-x64/bin';
const ext = new Uint8Array(0x200000).fill(255);
const cal = new Uint8Array(640).map((_, i) => (i * 37 + 11) & 255);
ext.set(cal, 0xF000);
mkdirSync('build', { recursive: true });
writeFileSync('build/cal_emu_ext.bin', ext);

const p = spawn('python', ['emu/boot_chain.py', '--isa', '../pi32v2-isa', '--serve', '--ext', 'build/cal_emu_ext.bin',
  ...(existsSync(tools) ? ['--tools', tools] : [])], { stdio: ['pipe', 'pipe', 'inherit'] });
let bad = 0;
const check = (ok, what) => { bad += !ok; console.log((ok ? 'ok    ' : 'FAIL  ') + what); };
class Emu extends LineLink {
  constructor() {
    super();
    createInterface({ input: p.stdout }).on('line', l => { if (!l.startsWith('#') && l !== '.') this.gotText(l + '\n'); });
  }
  async write(b) { p.stdin.write(new TextDecoder().decode(b).replace(/\r\n/, '\n') + '\n\n'); }
}
const link = new Emu();
const cmd0 = link.cmd.bind(link);
link.cmd = c => cmd0(c, 300000);

const crc16 = d => { let c = 0; for (const b of d) { c ^= b << 8; for (let j = 0; j < 8; j++) c = (c & 0x8000 ? c << 1 ^ 0x1021 : c << 1) & 0xFFFF; } return c; };
await link.cmd('ping');
const lines = await link.cmd('cal');
const rows = lines.filter(l => l.startsWith('cal '));
check(rows.length === 20, `20 rows (${rows.length})`);
const got = new Uint8Array(640);
let addrs = true;
rows.forEach((l, i) => {
  const [, a, h] = l.split(' ');
  addrs = addrs && parseInt(a, 16) === 0xF000 + 32 * i && h.length === 64;
  got.set(h.match(/../g).map(x => parseInt(x, 16)), 32 * i);
});
check(addrs, 'rows at 0xF000, 0xF020, ... with 32 bytes each');
check(got.every((b, i) => b === cal[i]), 'the bytes are the external flash\'s');
const crcLine = lines.find(l => l.startsWith('calcrc '));
check(crcLine && parseInt(crcLine.split(' ')[1], 16) === crc16(cal), `CRC matches (${crcLine})`);
check(/screen MAIN/.test((await link.cmd('state'))[0]), 'still the main screen');
p.stdin.write('QUIT\n');
p.kill();
console.log(bad ? bad + ' FAILED' : 'cal_emu: all passed');
process.exit(bad ? 1 : 0);
