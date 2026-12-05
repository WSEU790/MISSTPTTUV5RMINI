// MISST's SCREENSAVER in the built image in the emulator: it starts when the backlight would go off, a key ends it (and
// does nothing else), it ends by itself after its time, and OFF means never.
//   node tests/saver_emu.mjs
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
const wait = async ms => { const t = await up(); while (await up() - t < ms) await idle(40); };
const key = async (k, ms = 70) => { await link.cmd(`key ${k} ${ms}`); await idle(50); };
const saver = async () => (await state()).includes(' saver');

await link.cmd('ping');
const set = {};
for (const s of (await readConf(link)).sections)
  for (const r of await readSection(link, s.id))
    set[r.name] = async (v, want) => check((await putSetting(link, r.id, v)).value === want, r.name + ' ' + want);
check(set.SCREENSAVER, 'SCREENSAVER is in the settings');
await set.SLEEP(0, 'OFF');
await set.BACKLIGHT(1, '5S');
await set.SCREENSAVER(1, '1 MIN');
await key('EXIT');
const f0 = (await state()).match(/freq (\S+)/)[1];
await wait(3000);
check(!await saver(), '3 s: not yet');
await wait(3000);
check(await saver(), '6 s, where the light would go off: the rain');
await key('5');
const s = await state();
check(!s.includes(' saver') && s.includes('screen MAIN'), 'a key: the main screen again');
await wait(1500);
check(!(await state()).includes(' saver') && (await state()).match(/freq (\S+)/)[1] === f0, 'that key typed nothing');
await key('EXIT');
let t0 = await up();
while (!await saver()) await idle(20);
const t1 = await up();
check(t1 - t0 > 4000 && t1 - t0 < 6500, `the rain again, ${t1 - t0} ms after the key`);
while (await saver()) await idle(20);
const t2 = await up();
check(t2 - t1 > 58000 && t2 - t1 < 62000, `it ends by itself after ${t2 - t1} ms (the light off, as before)`);
await key('MENU');
await wait(6000);
check(!await saver(), 'not over the menu');
await key('EXIT');
await set.SCREENSAVER(0, 'OFF');
await key('EXIT');
await wait(8000);
check(!await saver(), 'OFF: never');
await set.BACKLIGHT(4, '20S');
p.stdin.write('QUIT\n');
p.kill();
console.log(bad ? bad + ' FAILED' : 'saver_emu: all passed');
process.exit(bad ? 1 : 0);
