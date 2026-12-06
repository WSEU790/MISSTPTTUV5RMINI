// MISST's MAIN STYLE in the built image in the emulator: CARDS at first, CLASSIC and back from the settings, A/B, and
// TX LOCK / REGION not offered over the cable. The emulator does not draw (emu/boot_chain.py skips UI_MainDraw); the
// drawing itself is checked on the PC: python tests/ui_preview.py (main_cards_*.png).
//   node tests/style_emu.mjs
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
const idle = async n => { for (let i = 0; i < n; i++) await link.cmd('ping'); };
const key = async (k, ms = 70) => { await link.cmd(`key ${k} ${ms}`); await idle(30); };
const state = async () => (await link.cmd('state'))[0];

await link.cmd('ping');
const rows = {};
for (const s of (await readConf(link)).sections)
  for (const r of await readSection(link, s.id))
    rows[r.name] = r;
check(rows['MAIN STYLE']?.value === 'CARDS', `MAIN STYLE is there, CARDS at first (${rows['MAIN STYLE']?.value})`);
check(!rows['TX LOCK'] && !rows.REGION, 'TX LOCK and REGION are not offered over the cable');
await idle(400);
await key('EXIT');
check(/screen MAIN/.test(await state()), 'the main screen, cards');
await key('AB');
check(/screen MAIN/.test(await state()), 'A/B: still the main screen (the cards swap)');
await key('AB');
check((await putSetting(link, rows['MAIN STYLE'].id, 1)).value === 'CLASSIC', 'MAIN STYLE CLASSIC');
await idle(40);
check(/screen MAIN/.test(await state()), 'classic: the main screen');
check((await putSetting(link, rows['MAIN STYLE'].id, 0)).value === 'CARDS', 'MAIN STYLE CARDS again');
await idle(40);
check(/screen MAIN/.test(await state()), 'cards again: the main screen');
p.stdin.write('QUIT\n');
p.kill();
console.log(bad ? bad + ' FAILED' : 'style_emu: all passed');
process.exit(bad ? 1 : 0);
