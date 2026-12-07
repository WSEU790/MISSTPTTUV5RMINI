# MISST for the UV-5R Mini

**MISST** is a build of [Open-UV5R-Mini](https://github.com/MegaTheLEGEND/Open-UV5R-Mini) themed for the
[MISST](https://misstptt.com) platform: the firmware is called MISST on the radio, and the screens use MISST's
colours (navy background, slate panels, sky-blue selections, violet name, amber warnings; `src/ui/theme.h`).
MISST also adds its own tones, under MENU → TRANSMIT, both sent on the air so the other side hears them:

| Item | Choices | What |
| --- | --- | --- |
| ROGER TONE | CLASSIC (stock), MISST, FALLING, BEEP, DOUBLE, CHIRP, MORSE K, NEXTEL, MOTOROLA, NEXTEL 2 | the sound of the roger beep when PTT is let go (ROGER must be ON) |
| TALK PERM | OFF, TRIPLE, MISST, CHIRP, SINGLE, NEXTEL, MOTOROLA, NEXTEL 2 | a talk permit tone after PTT, as on trunked radios: wait for it, then talk |

To build it on Windows: `build-misst.bat nrf` or `build-misst.bat nrfb`, for your kind of radio, writes
`build/misst-<kind>.bin` and, with the stock file in `firmware/`, `build/misst-<kind>.ufw`. It needs MSYS2's `make` and
the pi32v2-llvm toolchain in `../toolchain/`; full steps in [docs/BUILDING.md](docs/BUILDING.md).

**Tried on one radio:** an NRFB one (stock V0.04). Build `a8dd373` started but received nothing: that radio's RF chip is a
BK4829, set up as a BK4819. With the BK4829's own set-up (a build without transmit, put in over the cable as a system patch)
it receives on VHF and UHF (2026-12-02), and the next build transmits: voice heard on a second radio on UHF, with a tone set
too, and the beeps, FM radio, roger and talk permit tones are clear (2026-12-03, its owner's report). Not measured, and VHF transmit is not tried ([testing.md](testing.md), section 8). On the same radio (2026-12-06) RPT CHECK
came back from a GMRS repeater, AUTO ID sent the call sign, and DW REPLY answered on side B. **Don't use `a8dd373` or older on an NRFB radio.** No MISST build has been tried on an
NRF radio.

NEXTEL is the Direct Connect style chirp (1800 Hz), MOTOROLA the talk permit style one (911 Hz),
NEXTEL 2 the end of call style double beep (2300 Hz, "beep beep"). MISST has nothing to do with
either company; the names only say what the tones are like.

MENU → SYSTEM → SCREENSAVER (OFF, 1 MIN, 5 MIN, 15 MIN, NO LIMIT; OFF at first) shows green characters falling down
the screen, as in the film The Matrix, on the main screen when the radio is left alone. The rain starts where the backlight
would go off (BACKLIGHT 5S-20S; 30 s with BACKLIGHT ALWAYS), runs for the time chosen and then the screen goes dark as
before (with ALWAYS it goes back to the main screen); NO LIMIT keeps it going with the backlight on. Any key ends it and
does nothing else, a call or scan ends it too; it never comes up over a menu, a tool or while transmitting. The rain is
`src/ui/matrix.c`. It keeps the backlight on, so it uses more battery than a dark screen.

MISST's main screen (MENU → SYSTEM → MAIN STYLE: CARDS, the default, or CLASSIC) puts the side the keys act on in a
large outlined card: the outline blue, green while receiving and red while transmitting; the frequency large with its last
two digits small, outlined tags (mode, width, tone, shift) with the power at the right, and a dotted signal meter. The
other side is a small card under it, with its name, frequency and settings on one line, and A/B swaps them. The bottom
line shows notifications as before, and the A/B and MENU keys when there are none. The card layout follows the idea of
[Ferrite](https://github.com/FerriteFW/ferrite)'s main screen (firmware for the Radtel RT-950 Pro); the code is MISST's
own. `python tests/ui_preview.py` draws it on the PC (`build/ui/main_cards_*.png`).

MENU → TRANSMIT → CALL SIGN: your GMRS or amateur licence's call sign (like WRAB123 or KD2ABC; the radio refuses
anything that isn't shaped like one). Two things use it, and neither works without it:

- **RPT CHECK** (MENU → TRANSMIT, or a key in BUTTON MAP): one press transmits on the selected channel, with its tone,
  sends your call sign in Morse at 20 words a minute, lets go and listens for the repeater's tail. The bottom line then
  says `HIT S7 TAIL 1.8S` (it came back: how strong and how long), `NO TONE MATCH S7` (a carrier came back but your
  receive tone never opened the squelch: check RX TONE) or `RPT: NO ANSWER`. It won't start while someone is on the
  channel. PTT stops it.
- **AUTO ID** (MENU → TRANSMIT, OFF at first): when you let go of PTT and your call sign is due, the radio sends it in
  Morse before it stops transmitting. Due means not sent since power-on, or 15 minutes since the last time for a GMRS
  call (47 CFR 95.1751), 10 minutes for an amateur call (97.119). It never transmits by itself: no conversation, no ID.
  An RPT CHECK counts as an ID. Pressing PTT during the ID cuts it short.

On the cards, a signal shows its S-meter reading (S0 to S9, then S9+10 to S9+60: IARU Region 1, S9 = -93 dBm, from
the radio's RSSI, not checked against a signal generator) in place of RX, and the dots follow it; while transmitting the
dots show the microphone's level. MENU → TRANSMIT → PTT MODE: HOLD (as always) or ONE PUSH, where a press starts
transmitting and the next press ends it (with TX TIME OUT off, ONE PUSH still stops after 3 minutes). MENU → SCAN → DW
REPLY: with dual watch on, for 5 s after a signal either PTT answers on the side that heard it. MENU → SYSTEM → RX LED:
STEADY or BLINK while receiving. CLOCK HOUR and CLOCK MIN set a clock shown at the bottom right of the cards; the radio has
no clock crystal, so it runs from the CPU's timer and is lost at power-off.

MENU → SYSTEM → START SOUND (OFF, MISST, CHIME, CHIRP, NEXTEL, MOTOROLA, NEXTEL 2; OFF at first) plays a short
sound on the radio's speaker when it is switched on, never on the air. Choosing one in the menu plays it, to hear it.

MENU → SYSTEM → TX LOCK says where the radio may transmit. MISST starts on HAM+GMRS (the US amateur bands and the
GMRS channels) and shows TX LOCK and REGION in the menu, so `=` held at power-on is no longer needed to change them; they
can't be changed over the cable or from a phone. UNLOCKED is still offered only after switching on with `=` held. A
radio that already saved a TX LOCK keeps it until it is changed in the menu.

The tones are in `src/app/app.c` (`ROGER_*`, `TPT_*`: frequency in Hz and length in ms per step), easy to change.

Everything below is the upstream project's README and applies unchanged. The upstream warnings stand: no build is
known to be safe to flash.

---

# Open-UV5R-Mini

Open-source firmware for the **Baofeng UV-5R Mini** (NRF kind, stock V0.27), written in C and built only with open
tools. The idea is the same as the UV-K5's open firmware: a radio you can change yourself.

## Flash it from your browser

**[Open the web flasher](https://megathelegend.github.io/Open-UV5R-Mini/flash.html)** in Chrome or Edge on a computer. Pick the apps
you want, plug in the K1 cable, and it builds the firmware and puts it on the radio. There is nothing to install. After that,
[the Apps page](https://megathelegend.github.io/Open-UV5R-Mini/remote.html#apps) adds, updates and removes apps over the cable or
Bluetooth, and you can [make your own](docs/MAKE-APPS.md) there too.

**If you like the project, please star this repo.** It helps other people with this radio find it.

**Release 1.0.9 is not a finished radio.** Our build runs on one radio: screen,
every key, receive and squelch, transmit, the apps, FM broadcast and the Bluetooth scanner were each checked on it.
Much else is tested on the PC only ([docs/ROADMAP.md](docs/ROADMAP.md) says
which). No build is known to be safe to flash. Before you try it, read [docs/TESTING.md](docs/TESTING.md) and be
ready to open the case and use the ROM rescue route.

The firmware is our own code plus third-party code whose licence allows it ([docs/THIRD-PARTY.md](docs/THIRD-PARTY.md)):
JieLi's Apache-2.0 libraries for the FM receiver, audio and Bluetooth. Baofeng's stock firmware is used only as a
reference for how the hardware works; none of it is in this repo or in our builds.

## Which radio

There are two kinds of UV-5R Mini with `Hardware:V1.7`: the same radio with two builds of the stock firmware. To see
which one you have:
- **MENU › Radio Info** shows the Firmware line.
- Switch the radio off, then hold **8** while you switch it on. For about a second the screen shows the suffix.

| Suffix | Firmware | Stock file | Status here |
| --- | --- | --- | --- |
| `5RMINI NRF` | `V0.27` | [stock-nrf-v0.27.ufw](https://mega.nz/file/U5NSDIhZ#DqRVur6RPVay1ylKZFQsz2zrXnR3ZrAMBToPHgPnPvQ) | the kind our firmware is tried on |
| `5RMINI NRFB` | `V0.04` | [stock-nrfb-v0.04.ufw](https://mega.nz/file/NgFkWZTS#l4b9-Z6dSISLWBNc8OWMHYUfmzyFV_WT9f268APxnt0) | builds (`make ufw-nrfb`, and on the web page), receives, and transmits on UHF, on one radio with a BK4829 chip |

NRFB's settings area sits 4 KB further on, so **never flash a file made for one kind onto the other**. The web
flasher (both kinds) and `tools/setup.py` accept only the stock file whose SHA-256 they know.

The stock files are unofficial copies shared by a third party, the same ones
[Codeplug Studio](https://codeplug.mm9pdy.net) links to. This repo only links to them.

## What 1.0.9 has

| Part | State |
| --- | --- |
| Receive: frequency entry, squelch, S-meter, audio | **works on a radio** (2026-11-21) |
| Screen and keypad: A and B together, icons, menu in sections, typing text on the keypad | **works on a radio** |
| Transmit, with a TX lock (ham bands by default; GMRS / PMR446 / UHF CB by region; unlocked) | **transmits on a radio** (2026-11-24); VOX, PTT-ID and roger beep written, not all tried |
| AM with AM FIX (less distortion), and SSB as USB, receive only | AM as stock; AM FIX and USB since 1.0.5; PC-tested |
| Each VFO (A, B) with its own squelch | PC-tested |
| Broadcast FM in the VFO: tune to 87.5–108 MHz and it plays on the chip's FM receiver (WFM), back on the BK4819 when tuned away | **works on a radio** |
| Channels, A/B, scanning, CTCSS/DCS, DTMF, battery save and sleep, saving settings the stock way | written the stock way; PC-tested, not all tried on a radio |
| Dual watch | **works on a radio** |
| Crash handling: watchdog restart, a note on what crashed, a safe start after early restarts in a row | PC-checked only |
| Cable update mode (PTT-A + `=` at power-on), so the radio can be flashed again | **works on one radio at 9600** (2026-11-22), ours in and stock back, both ways |
| Web builder and flasher (build in the browser, flash over Web Serial) | **flashed one radio from stock to ours** (2026-11-27) |
| CHIRP programming, over the cable or Bluetooth | CHIRP's own UV-5R Mini driver works against ours on the PC (`tests/chirp_host.py`); not yet on a radio |
| Apps: spectrum, signal meter, channel book, snake; system info | **work on a radio** (2026-11-24) |
| FM broadcast radio app, with RDS | **plays on a radio** (2026-11-26); RDS decodes, weakly |
| APRS (beacon out, packets in); sub-GHz remotes (receive only) | written, PC-tested; the sub-GHz receiver saw a remote on a radio but couldn't decode it |
| Text messages to other radios (TEXT); an AES research mode with servers and channels, for a dummy load only | written, PC and emulator tested; not on a radio |
| Bluetooth (BLE): scanner, beacon, info | **work on a radio** (2026-11-27) |
| Bluetooth (BLE): serial link, CHIRP over Bluetooth, pairing | pairing by code, the remote control and reconnecting **work on a radio** with a PC (2026-11-30), not yet tried with a phone. CHIRP over Bluetooth: PC- and emulator-tested only |
| Updates in parts into a running radio (single apps, system patches) by cable or Bluetooth; task manager ([docs](docs/PATCH-UPDATE.md)) | **used on a radio** |
| Apps added later kept in the external flash | since 1.0.8; PC- and emulator-tested only |
| Settings and power-on picture from the web page (Tools tab) | written, tested in the emulator and the browser only |
| Remote control from a PC over the cable or Bluetooth, also as MCP tools | **works on a radio**; not tried with a phone |
| Clock on the screen, digital voice | to do |

What was tried on a radio was tried on one radio, by one person. Details and the order of work:
**[docs/ROADMAP.md](docs/ROADMAP.md)**.

## What's on the radio

| Menu | What |
| --- | --- |
| CHANNEL, SCAN, TRANSMIT, SYSTEM | the radio's settings, as stock's, numbered on across the sections |
| APPS | FM RADIO, SPECTRUM, SIGNAL METER, CHANNELS, APRS, SUB-GHZ, SNAKE, MORSE, FREQ COPY, WEATHER, HEARD, WATERFALL, FREQ LIST, MARINE, TIMER, HAM REF, TEXT ([docs/TEXT.md](docs/TEXT.md)) |
| Apps to add | BITCHAT, BREAKOUT, CW BEACON, ANTENNA, DODGE, REFLEX, GLASS, LEVEL, SAT, MDC ID, TONECALL, TRUNK (an experiment), CALC, METRONOME, MINES, AES TEXT (research only, for a dummy load): put into the external flash from the [Apps page](https://megathelegend.github.io/Open-UV5R-Mini/remote.html#apps), source in [UV-5R-Mini-Apps](https://github.com/MegaTheLEGEND/UV-5R-Mini-Apps) |
| BLUETOOTH | BLE SCAN, BT BEACON, BT SERIAL, BT CHIRP, BT INFO ([docs/BLUETOOTH.md](docs/BLUETOOTH.md)), FIND HUB (experimental, off by default, [docs/FINDHUB.md](docs/FINDHUB.md)) |
| ABOUT | name, version, build, radio kind; **1** opens SYSTEM INFO |

Bandwidth (MENU › BANDWIDTH or the BW key) is WIDE, NARROW, or BROADCAST between 64 and 108 MHz. Text (channel
names, call signs) is typed on the keypad as on a phone: 2 = A B C, F switches to numbers. Each app has its own
switch in `features.mk`; the web flasher starts with Bluetooth, SUB-GHZ and APRS off, as experimental. Keys, menus
and typing: **[docs/RADIO.md](docs/RADIO.md)**.

## Screenshots

Drawn on a PC by the firmware's own screen code (`python tests/ui_preview.py --screenshots`), 4x size.

| Main screen | Receiving, long channel name on B | Typing a frequency | Broadcast FM in the VFO |
| --- | --- | --- | --- |
| ![Main screen](docs/screenshots/main_idle.png) | ![Receiving](docs/screenshots/main_rx.png) | ![Typing a frequency](docs/screenshots/main_entry.png) | ![Broadcast FM on A](docs/screenshots/main_wfm.png) |

| Menu: sections | A section, numbered on from the last | Typing a channel name (ABC: letters) | Hidden items (switched on with `=` held) |
| --- | --- | --- | --- |
| ![Menu](docs/screenshots/menu.png) | ![Channel section](docs/screenshots/menu_channel.png) | ![Channel name](docs/screenshots/menu_name.png) | ![Hidden menu items](docs/screenshots/menu_hidden.png) |

| FM radio | Spectrum | Signal meter | Channel book | System info | Snake |
| --- | --- | --- | --- | --- | --- |
| ![FM radio](docs/screenshots/app_fm.png) | ![Spectrum](docs/screenshots/app_spectrum.png) | ![Signal meter](docs/screenshots/app_meter.png) | ![Channel book](docs/screenshots/app_channels.png) | ![System info](docs/screenshots/app_sysinfo.png) | ![Snake](docs/screenshots/app_snake.png) |

## Getting it on a radio

Read [docs/TESTING.md](docs/TESTING.md) first: back up your radio's flash (it holds your calibration) and know the
rescue route. Then either:

- **The web flasher** (Chrome or Edge on a desktop): <https://megathelegend.github.io/Open-UV5R-Mini/flash.html>
  (the site's front page, <https://megathelegend.github.io/Open-UV5R-Mini/>, says what the project is). It builds
  the firmware in your browser with the switches you pick, fetches the stock file and MM9PDY's loader patch itself,
  checks everything and flashes over the K1 cable. How it works: [docs/WEB-FLASHER.md](docs/WEB-FLASHER.md).
- **Your own build**: [docs/BUILDING.md](docs/BUILDING.md) has every step, from the tools to a file on the radio. In
  short, after the one-time set-up: `make ufw TOOLCHAIN=<pi32v2-llvm>/bin`.

A release tag (`v1.0.9`) makes a draft GitHub release with `firmware.bin` for a few switch sets, never a `.ufw` (that
would hold Baofeng's loader); `tools/mkufw.py` or the web flasher combines one with your own stock file.

## Working on it

Download the stock file for your radio (links above) into `firmware/`. It isn't in this repo, because it's
Baofeng's code.

```powershell
python tools/setup.py                                                      # check and unpack it into build/
python tools/uv5r_flasher.py                                               # flasher, with an emulated radio to practise on
```

Using Claude Code or another AI agent? Point it at [AGENTS.md](AGENTS.md): the rules, the context and how to
contribute.

| Folder | What's in it |
| --- | --- |
| `src/` | The radio firmware: `driver/` (chips), `radio/` (radio behaviour), `store/` (calibration, channels, settings), `app/` (keys, main loop, apps), `ui/` (screens, icons), `update/` (cable update mode), `bt/` (Bluetooth), `platform/jl_sdk/` (glue for JieLi's libraries), `bsp/` |
| `assets/` | Icons as editable pixel-art text, turned into C by `tools/mkassets.py` |
| `tools/` | Unpack, build, check and flash `.ufw` files; disassembler; `tools/lift/` turns stock code into C for reading; remote control (`radiomon.py`), Bluetooth bridge for CHIRP (`ble_serial.py`), sub-GHz helpers |
| `web/` | The web builder and flasher |
| `emu/` | Emulator: runs our image for tests, and traces what the stock code does |
| `tests/` | Tests run on the PC, and a preview of the screen (`tests/ui_preview.py`) |
| `docs/` | Everything else, listed below |
| `build/` | Generated locally; never committed (it holds stock-derived files) |

Folder rules, naming and how assets are stored: **[docs/LAYOUT.md](docs/LAYOUT.md)**.

## Docs

| Doc | Read it for |
| --- | --- |
| [ROADMAP](docs/ROADMAP.md) | What's done, what was tried on a radio, and what's next |
| [RADIO](docs/RADIO.md) | Using the firmware: keys, menus, typing text, remote control from the PC |
| [TESTING](docs/TESTING.md) | Flashing a radio safely, crashes, and getting back to stock |
| [BUILDING](docs/BUILDING.md) | Building the firmware and putting it on a radio: tools, commands, feature switches |
| [WEB-FLASHER](docs/WEB-FLASHER.md) | The web builder and flasher: use, what the site holds, tests |
| [MAKE-APPS](docs/MAKE-APPS.md) | Make your own app on the web page and install it |
| [BLUETOOTH](docs/BLUETOOTH.md) | Bluetooth: the apps, CHIRP over Bluetooth, pairing, how the BLE backend works |
| [PATCH-UPDATE](docs/PATCH-UPDATE.md) | Apps and system updates in a running radio, and where they sit in the flash |
| [BITCHAT](docs/BITCHAT.md), [TEXT](docs/TEXT.md), [FINDHUB](docs/FINDHUB.md) | Those apps |
| [LAYOUT](docs/LAYOUT.md) | Where code goes, naming, and how icons and other assets are stored |
| [MATCHING](docs/MATCHING.md) | The byte-for-byte stock rebuild |
| [RE-NOTES](docs/RE-NOTES.md) | Hardware findings: pins, chips, memory |
| [FIRMWARE](docs/FIRMWARE.md) | The `.ufw` file format |
| [UPDATE-MODE](docs/UPDATE-MODE.md) | How the radio receives new firmware |
| [EMULATOR](docs/EMULATOR.md) | The emulator |
| [LIFTER](docs/LIFTER.md) | Reading the stock code as C |
| [K5-FEATURES](docs/K5-FEATURES.md) | The features of the UV-K5 and other firmwares, and which of them we have |
| [THIRD-PARTY](docs/THIRD-PARTY.md) | Third-party code and libraries, and their licences |

## Licence

Not chosen yet: until it is, this repo has no licence of its own. Third-party parts keep theirs
([docs/THIRD-PARTY.md](docs/THIRD-PARTY.md)).
