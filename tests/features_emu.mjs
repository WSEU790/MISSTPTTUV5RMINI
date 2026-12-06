// MISST's PTT MODE, DW REPLY, RX LED and CLOCK in the built image in the emulator: the rows are there with their
// defaults, each takes its values, and the clock runs from the time set. PTT itself can't be pressed here (not over the
// link, not in emu/boot_chain.py): ONE PUSH and DW REPLY are in testing.md for a radio.
//   node tests/features_emu.mjs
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

await link.cmd('ping');
const rows = {};
const read = async () => {
  for (const s of (await readConf(link)).sections)
    for (const r of await readSection(link, s.id))
      rows[r.name] = r;
};
await read();
check(rows['PTT MODE']?.value === 'HOLD', `PTT MODE there, HOLD at first (${rows['PTT MODE']?.value})`);
check(rows['DW REPLY']?.value === 'OFF', `DW REPLY there, OFF at first (${rows['DW REPLY']?.value})`);
check(rows['RX LED']?.value === 'STEADY', `RX LED there, STEADY at first (${rows['RX LED']?.value})`);
check(rows['CLOCK HOUR'] && rows['CLOCK MIN'], 'CLOCK HOUR and CLOCK MIN there');
check((await putSetting(link, rows['PTT MODE'].id, 1)).value === 'ONE PUSH', 'PTT MODE ONE PUSH');
check((await putSetting(link, rows['DW REPLY'].id, 1)).value === 'ON', 'DW REPLY ON');
check((await putSetting(link, rows['RX LED'].id, 1)).value === 'BLINK', 'RX LED BLINK');
check((await putSetting(link, rows['CLOCK HOUR'].id, 13)).value === '13', 'CLOCK HOUR 13');
check((await putSetting(link, rows['CLOCK MIN'].id, 59)).value === '59', 'CLOCK MIN 59');
for (let i = 0; i < 40; i++) await link.cmd('ping');
await read();
check(rows['CLOCK HOUR'].value === '13' && rows['CLOCK MIN'].value === '59', `the clock kept (${rows['CLOCK HOUR'].value}:${rows['CLOCK MIN'].value})`);
check((await putSetting(link, rows['PTT MODE'].id, 0)).value === 'HOLD', 'PTT MODE back to HOLD');
// CALL SIGN, AUTO ID (RPT CHECK transmits: only on the radio, not over the link)
check(rows['CALL SIGN'] && rows['CALL SIGN'].value === '', `CALL SIGN there, empty at first (${rows['CALL SIGN']?.value})`);
check(rows['AUTO ID']?.value === 'OFF', `AUTO ID there, OFF at first (${rows['AUTO ID']?.value})`);
check(!rows['RPT CHECK'], 'RPT CHECK not over the link');
let refused = false;
try { await putSetting(link, rows['CALL SIGN'].id, 'MISST'); } catch (e) { refused = /call sign/.test(e.message); }
check(refused, 'CALL SIGN: MISST refused');
check((await putSetting(link, rows['CALL SIGN'].id, 'wrab123')).value === 'WRAB123', 'CALL SIGN: wrab123 kept as WRAB123');
check((await putSetting(link, rows['AUTO ID'].id, 1)).value === 'ON', 'AUTO ID ON');
check((await putSetting(link, rows['CALL SIGN'].id, '')).value === '', 'CALL SIGN cleared');
check(/screen MAIN/.test((await link.cmd('state'))[0]), 'still the main screen');
p.stdin.write('QUIT\n');
p.kill();
console.log(bad ? bad + ' FAILED' : 'features_emu: all passed');
process.exit(bad ? 1 : 0);
