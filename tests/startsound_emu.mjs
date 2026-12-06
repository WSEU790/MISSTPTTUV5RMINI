// MISST's START SOUND in the built image in the emulator: choosing one plays it (to hear it), it stops by itself, OFF
// plays nothing. (TX LOCK, in the same byte, is hidden from the cable: testing.md has it.)
//   node tests/startsound_emu.mjs
import { spawn } from 'node:child_process';
import { existsSync } from 'node:fs';
import { createInterface } from 'node:readline';
import { readConf, readSection, putSetting } from '../web/lib/settings.js';
import { LineLink } from '../web/lib/remote.js';

const tools = '../toolchain/pi32v2-llvm/pi32v2-llvm-23.1.6-2-windows-x64/bin';   // this repo's build-misst.bat toolchain, if there
const p = spawn('python', ['emu/boot_chain.py', '--isa', '../pi32v2-isa', '--serve', ...(existsSync(tools) ? ['--tools', tools] : [])], { stdio: ['pipe', 'pipe', 'inherit'] });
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
const state = async () => (await link.cmd('state'))[0];
const up = async () => Number(/up_ms (\d+)/.exec(await state())[1]);
const idle = async n => { for (let i = 0; i < n; i++) await link.cmd('ping'); };
const playing = async () => (await state()).includes(' start');

await link.cmd('ping');
const rows = {};
for (const s of (await readConf(link)).sections)
  for (const r of await readSection(link, s.id))
    rows[r.name] = { id: r.id, sec: s.id };
check(rows['START SOUND'], 'START SOUND is in the settings');
check(!await playing(), 'OFF at first: nothing played at power-on');
for (const [v, want, ms] of [[1, 'MISST', 610], [2, 'CHIME', 610], [5, 'MOTOROLA', 210], [6, 'NEXTEL 2', 330]]) {
  check((await putSetting(link, rows['START SOUND'].id, v)).value === want, 'START SOUND ' + want);
  const t0 = await up();
  check(await playing(), want + ': plays when chosen');
  while (await playing()) await idle(2);
  const t = await up() - t0;
  check(t >= ms - 60 && t <= ms + 150, `${want}: done by itself after ${t} ms (about ${ms})`);
}
check((await putSetting(link, rows['START SOUND'].id, 0)).value === 'OFF', 'START SOUND OFF');
await idle(5);
check(!await playing(), 'OFF: nothing played');
p.stdin.write('QUIT\n');
p.kill();
console.log(bad ? bad + ' FAILED' : 'startsound_emu: all passed');
process.exit(bad ? 1 : 0);
