# Mobile Braille Embosser (Braillatron)

Repository overview: [../README.md](../README.md)

> **Building the printer-only embosser?** That is the project's default build. Go to the [Embosser Skeleton Build Guide](specs/Embosser%20Skeleton%20Build%20Guide.md). The rest of this page is developer setup for the **notetaker**, the version with braille keys and apps.

Software for the Braillatron portable braille embosser: Pi-side UI daemon, motion/telemetry services, and Arduino co-processor firmware.

This guide gets you from a fresh clone to a working UI on a Linux dev machine using **only a standard USB keyboard** — no Orange Pi, Arduino, or mechanical key matrix required.

## What you can try without hardware

| Feature | Works on a dev PC? |
| --- | --- |
| Focus navigation (home screen apps) | Yes |
| Visual display (UI chrome, ncurses bench) | Yes (`make display` or `BRAILLATRON_DISPLAY=1`) |
| Global menu overlay | Yes |
| Braille chord commit (evdev bench) | Yes (`make host-chord-test`) — commits on release of all dot keys |
| Braille dots → letters | Needs liblouis (see below) |
| Offline apps (Timer, Dictionary, Spelling, Contacts) | Yes — core logic covered by `make check` self-tests |
| connectd network apps (YouTube, Music, Weather, …) | Partial — UI + IPC self-tests; playback/API needs connectd + network on Pi |
| Motion / embossing | No on a dev PC (no Klipper/Moonraker); see **motion_enabled** below |
| TTS / braille display / STT | Stub backends log to stderr unless you build with `BRAILLATRON_A11Y=1` |

All UI feedback is printed to the terminal as `[ui]`, `[tts]`, `[braille]`, and `[display]` lines. You do not need speakers or a refreshable display to develop. With `make display`, navigation chrome also renders in the terminal via ncurses when stdout is a TTY.

## Prerequisites

- Linux with `g++` (C++17), `make`, and kernel headers (`linux/input-event-codes.h` — usually in `kernel-headers` or `linux-libc-dev`)
- A USB keyboard with a standard QWERTY layout (the bench map uses the **F / D / S** and **J / K / L** home rows for braille dots)
- Read access to `/dev/input/event*` (typically membership in the `input` group, or run from a graphical session on Fedora/Ubuntu)

Optional, for braille-to-text translation on the host:

- `liblouis-devel` (Fedora) or `liblouis-dev` (Debian) — then rebuild with accessibility backends (see **Braille text input** below)
- `libsqlite3-dev` / `sqlite3` (Fedora/Debian) — required for `make dictionary-test` and Dictionary app on Pi

## Build

From the repository root or `daemon-dietpi/`:

```bash
make braillatron-ui          # from daemon-dietpi/
# or
make ui                      # from repo root
```

This produces `braillatron-ui` with stub accessibility backends. For terminal visual chrome during bench development:

```bash
make display   # BRAILLATRON_DISPLAY=1 — ncurses UI chrome when stdout is a TTY
```

Other useful targets:

```bash
make check                                              # build + run 25 host self-tests
make list-tests                                         # index of all self-test binaries
make host-chord-test && ./braillatron-host-chord-test   # evdev chord commit logic, no keyboard
make motion-test && ./braillatron-motion-test           # kinematics math only
make connect-test && ./braillatron-connect-test         # async IPC + connect client
make timer-test && ./braillatron-timer-test             # TimerService
make dictionary-test && ./braillatron-dictionary-test   # SQLite dictionary store (needs libsqlite3-dev)
make spelling-test && ./braillatron-spelling-test       # spelling list store
```

Individual targets also exist for contacts, music, weather, podcasts, radio, library, and gmail backends — all are included in `make check`.

### Self-tests

Run `make check` to build and execute all host self-tests (from repo root or `daemon-dietpi/`). Run `make list-tests` for a full index of binaries, coverage areas, and optional dependencies (`libsqlite3`, `liblouis`).

Optional liblouis self-test (requires `liblouis-dev` / `liblouis-devel`):

```bash
make check-liblouis
```

## Display architecture

Braillatron has two display layers with different audiences and hardware paths.

### Wired local display — `src/ui/display/` (inside `braillatron-ui`)

Renders UI chrome on the physical screen attached to the Pi (SPI ST7789, or opt-in HDMI/`fbdev` when `hdmi_enabled=true`) or ncurses on a dev bench. Primary audience: sighted users or sighted helpers working alongside the braille user.

Config: [`daemon-dietpi/config/display.conf`](daemon-dietpi/config/display.conf) (`backend`, `fbdev`, `hdmi_enabled`, etc.).

### Wireless remote display — `src/display/` + `braillatron-displayd`

`displayd` serves the browser UI at `:8080` with pairing auth; `braillatron-ui` publishes frames over a Unix socket via `remote_frame_publisher`. Primary audience: development control panel (keyboard/mouse in browser) and remote viewing over LAN.

Config: `/etc/braillatron/remote-display.conf` or `/data/braillatron/settings/remote-display.conf`.

## Enable USB keyboard bench input

The built-in key matrix and Arduino link are optional when `allow_missing_arduino=true` (the default in `config/hardware.conf`). To drive the UI from your USB keyboard, turn on evdev bench mode.

**Option A — use the bench preset:**

```bash
cp config/keyboard-bench.conf config/keyboard.conf
```

**Option B — edit `config/keyboard.conf` manually:**

```ini
evdev_enabled=true
evdev_grab=false
```

Set `evdev_grab=true` only if you want the Pi-style behavior where Braillatron exclusively owns the keyboard (fine on a dedicated test device; awkward on your daily desktop).

## Run

From `daemon-dietpi/`:

```bash
BRAILLATRON_CONFIG=config ./braillatron-ui
```

You should see startup status, missing-device notices (expected without hardware), and:

```
keyboard: evdev listening on /dev/input/eventN (bench mode)
braillatron-ui profile=skeleton_v5
```

Press **Ctrl+C** to quit.

### Auto-start on local login (SSH stays a normal shell)

For bench development on a Linux PC, you can launch the ncurses UI automatically when you log in on a **local virtual console** (`tty1`, etc.), while **SSH sessions** keep a regular shell for coding:

```bash
./deploy/os/install-bench-login.sh
```

Log out and back in on the local console (or switch to a text tty with **Ctrl+Alt+F3**). The hook runs `make display` if needed, then starts `braillatron-ui`. **Ctrl+C** returns you to your login shell.

- **SSH** — unaffected; use it for build/edit work as usual
- **Skip once** — `BRAILLATRON_BENCH_AUTO=0 login`
- **Remove hook** — `./deploy/os/install-bench-login.sh --uninstall`

Run the UI manually anytime without the hook (auto-detects liblouis when installed):

```bash
./deploy/os/braillatron-bench-console.sh
```

The bench console script builds with `BRAILLATRON_LIBLOUIS=1` when `pkg-config liblouis` and UEB tables are present; otherwise it falls back to the stub build with a stderr warning.

### Run from the project root

```bash
cd mobile-braille-embosser/daemon-dietpi
BRAILLATRON_CONFIG="$(pwd)/config" ./braillatron-ui
```

## Default key map

Mappings live in `daemon-dietpi/config/evdev_map.conf`. Defaults emulate the physical Perkins layout:

| Key | Braillatron action |
| --- | --- |
| **↑ / ↓** | Move focus (or move in the menu overlay when open) |
| **Enter** | Activate focused app / menu item |
| **Backspace** | Delete typed text / back out of menu |
| **`** (grave) | Toggle global menu overlay |
| **Tab** | Speech control: short press stops current speech (next announcement speaks); hold ~0.5s toggles speech mute |
| **Right Super** (hold) | Push-to-talk dictation gate |
| **Backspace + Enter** (hold ~2s) | Restart UI (`systemctl restart braillatron-ui`) |
| **Tab + Right Super** (hold ~2s) | Reboot the whole system |
| **F** | Braille dot 1 |
| **D** | Braille dot 2 |
| **S** | Braille dot 3 |
| **J** | Braille dot 4 |
| **K** | Braille dot 5 |
| **L** | Braille dot 6 |

On the **USB keyboard bench path**, braille letters are **chords**: press the dot keys (you can roll them slowly), then release **all** dot keys to commit. The physical Arduino keyboard still uses a **40 ms** integration window (unchanged). Examples (Grade 1 / Perkins):

| Letter | Dots | Keys |
| --- | --- | --- |
| `a` | 1 | **F** |
| `b` | 1-2 | **F** + **D** |
| `c` | 1-4 | **F** + **J** |
| `d` | 1-4-5 | **F** + **J** + **K** |
| `l` | 1-2-3 | **F** + **D** + **S** |

When a chord resolves, the translated character is appended to the home-screen composer line (shown as `> …` above the app list) and to app text fields when an app is active. Unrecognized chords show a toast and boundary haptic.

## Guided walkthrough

1. **Start the UI** (commands above). Confirm `evdev listening` appears in the log.
2. **Home screen** — press **↓** a few times. Each step announces the focused app (`Document`, `Dictionary`, `Spelling`, `Calculator`, `Wikipedia`, `YouTube`, …) on stderr.
3. **Open the menu** — press **`** (grave). Use **↑ / ↓** to move, **Enter** to select, **Backspace** to go back. With a standalone app active, the overlay includes Quick Status, Timer, Morse, Paper Nav, and Save & Exit.
4. **Type braille** — on the home screen, press and release **F** (letter `a` with liblouis). Typed text appears in the `> …` composer line. With the default stub build, you get an "Unrecognized chord" toast instead; use `braillatron-bench-console.sh` or an a11y build for full text (next section).
5. **Activate an app** — focus `Wikipedia` with **↓**, press **Enter**. The app session takes over chord and D-pad routing until you exit.
6. **Document dictation (optional)** — with `BRAILLATRON_A11Y=1` and Vosk installed, enable **Dictation in Document** in Settings; hold **Right Super** (Speech) to dictate into the BRF.

## Braille text input on the host

The default `make braillatron-ui` build links **stub** backends. Navigation and menus work; chord back-translation is disabled without liblouis.

To enable braille translation on a dev machine (liblouis only — no BRLTTY/Vosk required):

```bash
# Fedora example
sudo dnf install liblouis-devel liblouis

cd mobile-braille-embosser/daemon-dietpi
make BRAILLATRON_LIBLOUIS=1 clean braillatron-ui braillatron-liblouis-test
./braillatron-liblouis-test
BRAILLATRON_CONFIG=config ./braillatron-ui
```

For the full accessibility stack (TTS via Speech Dispatcher, refreshable braille via BRLTTY, STT via Vosk):

```bash
sudo dnf install liblouis-devel speech-dispatcher-devel brltty-devel vosk-devel

make BRAILLATRON_A11Y=1 clean braillatron-ui
BRAILLATRON_CONFIG=config ./braillatron-ui
```

Speech Dispatcher, BRLTTY, and Vosk can still be absent at runtime — the UI falls back to stderr logging for those backends while liblouis handles dot translation.

**Braille input code** and **Braille grade** are separate `ui.conf` settings (open **`** → Settings). **Braille input code** (`braille_input_table`) selects UEB Math vs Nemeth for keyboard chord back-translation. **Braille grade** (`braille_table`) cycles emboss/output forward translation and refreshable braille through UEB G1/G2 combined with UEB Math or Nemeth: `ueb_g1_math`, `ueb_g1_nemeth`, `ueb_g2_math`, `ueb_g2_nemeth`. Nemeth presets prefer a UEB literary table plus `nemethdefs.cti` (override with `LOUIS_NEMETH_TABLE`); if no overlay compiles, they fall back to the matching UEB literary table alone.

On a fully provisioned Pi image, bootstrap installs these libraries automatically and enables **appliance mode** (boot straight into Braillatron, SSH for dev). See [Pi SD Image Software Build Guide](specs/Pi%20SD%20Image%20Software%20Build%20Guide.md).

For a similar local-console experience on a **dev PC** (ncurses bench), use [`deploy/os/install-bench-login.sh`](deploy/os/install-bench-login.sh) — SSH sessions stay a normal shell.

**Pi display surfaces (appliance):**

| Surface | When | What you see |
| --- | --- | --- |
| **HDMI** | Default: `hdmi_enabled=true` and `/dev/fb0` | UI chrome on the monitor. `sudo fix-hdmi-appliance.sh` if the screen stays blank |
| **SPI panel** | `/dev/spidev3.0` + GPIO configured | Same UI chrome on the HAT display |
| **Remote display** | Settings → Remote display | Same chrome in a browser at `:8080` with pairing auth for a laptop assistant; USB keyboard stays on the Pi |
| **SSH** | Always | Admin shell — use `ssh -L 8080:127.0.0.1:8080` when LAN access is disabled |

A connected HDMI monitor shows the UI after reboot. For a sighted helper on another computer, enable **Remote display** in Settings, show the pairing code, and open `http://<pi-ip>:8080` (or `http://localhost:8080` through an SSH tunnel).

Force TTS-only (no visual UI): `BRAILLATRON_HEADLESS=1` at bootstrap or set in `/etc/braillatron/appliance.env`, then `systemctl restart braillatron.target`. Re-enable visual UI: [`deploy/os/setup-dev-console-mode.sh`](deploy/os/setup-dev-console-mode.sh).

## Computer cable (BRF in, Braille out)

The Orange Pi USB-A ports are host ports. Arduino and the Monster8 already use two of them. A third free USB-A jack is the computer cable: plug a USB-serial adapter into that jack. `brf_cable_device=auto` opens the first `/dev/ttyUSB*` that is not the Arduino. It does not open `/dev/ttyACM*` (that is the keyboard co-processor) and it does not open the Klipper board.

115200 baud, 8 data bits, no parity, 1 stop bit. The job is North American Braille ASCII, the same bytes Graham Braille Editor's generic text embosser writes (`CRLF` lines, form feed at the end). Optional first line names the file:

```text
BRF1 worksheet.brf
,A CAPITAL LETTER
\f
```

On the sending computer, hold the serial port open for the whole write. From a Linux machine with the adapter on `/dev/ttyUSB0`:

```bash
stty -F /dev/ttyUSB0 115200 raw -echo
printf 'BRF1 worksheet.brf\n' | cat - worksheet.brf <(printf '\f') > /dev/ttyUSB0
```

The device stores the file in the library and back-translates it for speech (the same liblouis path as Graham Braille Editor: `en-us-brf.dis` plus the UEB table, then the opening-quote repair). With `brf_cable_emboss=ask` (the default), Enter embosses the original cells and Backspace keeps the file without printing. `always` embosses immediately. `store` only files it.

Opening a `.brf` from Library, a USB stick, or LocalSend uses that same split: speech is the back-translation, Print embosses the Braille that arrived.

## Configuration layout

When `BRAILLATRON_CONFIG` is unset, the daemon reads from `./config/`. Important files:

| File | Purpose |
| --- | --- |
| `hardware.conf` | Serial device, `allow_missing_arduino`, `motion_enabled`, Klipper config path, BRF USB-serial cable |
| `klipper.conf` | Moonraker URL, emboss stroke/speed, feed speeds |
| `keyboard.conf` | Serial + evdev bench input |
| `evdev_map.conf` | USB key → logical key map (edit for non-QWERTY layouts) |
| `ui.conf` | TTS, braille, STT, haptics toggles, visual display toggle, document dictation |
| `display.conf` | Display backends (`auto`/`spi`/`fb`/`ncurses`/`stub`), spidev, fbdev, GPIO, remote publisher, HDMI (`hdmi_enabled=true` by default) |
| `remote-display.conf` | displayd HTTP/WebSocket listener, pairing, LAN access (`/data/braillatron/settings/` on Pi) |
| `localsend.conf` | LocalSend receive-only sidecar (`enabled`, port `53317`, HTTP) |

### LocalSend setup (receive files from phone/PC)

Braillatron runs a **receive-only** LocalSend listener as device **Braillatron** on port **53317** (HTTP, encryption off).

1. Install [LocalSend](https://localsend.org) on your phone or computer.
2. Put the phone on the **same Wi‑Fi/LAN** as the Pi (or use the Pi’s Ethernet IP).
3. In LocalSend **settings**, turn **encryption / HTTPS off** (use HTTP).  
   Or add the device manually: `<pi-ip>:53317`.
4. Send files to **Braillatron**. They auto-accept.

Where files land:

| What you send | Destination on the Pi |
| --- | --- |
| `cookies.txt` / YouTube cookies | `/data/braillatron/credentials/incoming/` |
| `imap.ini` / school email app password | `/data/braillatron/credentials/incoming/` |
| EPUB, TXT, BRF, M4B, ZIP | `/data/braillatron/library/import/` |
| MP3, FLAC, M4A, … | `/data/braillatron/music/` |
| OPML / podcast XML | `/data/braillatron/podcasts/import/` |
| CSV / JSON word lists | `/data/braillatron/spelling/custom/` |

On the device, open the **LocalSend** app for spoken step-by-step setup (Enter advances). Service: `braillatron-localsend`.

### School email (IMAP + app password)

Google consumer Gmail can still use **Settings → Accounts → Link Gmail** (OAuth device flow). School accounts that only allow IMAP + app passwords use this path instead:

1. On a PC, create `imap.ini` (never commit this file):
   ```
   email=student@school.edu
   password=your-app-password
   # optional if auto-detect is wrong:
   # imap_host=outlook.office365.com
   ```
2. Send `imap.ini` to the device with LocalSend, or copy to `/data/braillatron/credentials/incoming/imap.ini` (or install directly as `/data/braillatron/credentials/gmail/imap.ini` mode `0600`).
3. On the device: **Settings → Accounts → Link IMAP email**. Success announces “IMAP linked as …”.
4. Check **IMAP status**. Open the **Gmail** app to list/read inbox (IMAP when linked).
5. Helper: `sudo braillatron-install-gmail-imap` prepares the credentials directory.

`gmail.conf` `auth_mode=auto` prefers IMAP when credentials are present. Send/reply over SMTP is not wired yet for the IMAP path.

Production paths on the Pi are under `/etc/braillatron/`. App-specific configs (`dictionary.conf`, `spelling.conf`, `music.conf`, `weather.conf`, `gmail.conf`, etc.) are installed by `deploy/install.sh`. See the [Pi SD Image Software Build Guide](specs/Pi%20SD%20Image%20Software%20Build%20Guide.md) for deployment, **testing on the Pi** (no GUI, journal + TTS), bench keyboard setup, and rebuild/update steps.

### `motion_enabled` — dev bench vs Pi deploy

Two flags gate motion; both must be set for embossing on hardware:

| Setting | Dev PC / keyboard bench | Pi with Monster8 wired |
| --- | --- | --- |
| `hardware.conf` `motion_enabled` | Leave `false` (C++ default) or omit — no homing, no sentinel motion | `true` (shipped in repo `config/hardware.conf`) |
| `klipper.conf` `enabled` | `false` (default) — no Moonraker connection | `true` after Moonraker responds on `:7125` |

On a dev PC, `braillatron-ui` runs without Klipper; kinematics self-tests (`make motion-test`) exercise math only. On the Pi, `braillatron-sentinel` performs boot homing when `motion_enabled=true`, and `braillatron-ui` bridges emboss commands to Moonraker when `klipper.conf` is enabled. Set `motion_enabled=false` on a Pi bench without Monster8 to skip homing and motor tests.

### Pi rebuild (`deploy/install.sh`)

On the Orange Pi (aarch64), `sudo bash deploy/install.sh` automatically:

1. Installs **libvosk** (prebuilt; not in Debian apt) via `deploy/install-vosk-lib.sh`
2. Builds and installs daemons with STT/TTS/braille backends enabled
3. Downloads the default **Vosk STT model** (`vosk-model-small-en-us-0.15`, ~40 MB) to `/data/braillatron/vosk-models/` if missing

Manual helpers (also installed to `/usr/local/bin/`):

```bash
sudo braillatron-install-vosk-lib      # libvosk.so + vosk_api.h (aarch64 only)
sudo braillatron-install-vosk-model    # re-download STT model to /data
```

On a read-only root, remount first: `sudo braillatron-remount-rw`. Full first-time setup still uses `sudo bash deploy/bootstrap-dietpi.sh`, which runs the same Vosk steps plus package install and appliance mode.

**A/B OTA is not implemented.** There is no RAUC, Mender, or dual-bank update path. Field updates are `deploy/install.sh` on an existing image, or a full SD/eMMC image refresh ([Pi SD Image Software Build Guide](specs/Pi%20SD%20Image%20Software%20Build%20Guide.md); V9 §6.5).

Network apps require `braillatron-connectd` running (started by `braillatron.target` on the Pi). On-device bring-up: [Connectivity Follow-Up Checklist](specs/Connectivity%20Follow-Up%20Checklist.md).

## Klipper / Moonraker (Monster8 Option A)

Production motion uses **MKS Monster8 V2 + Klipper over USB**, not Pi UART step pulses. Canonical wiring: [Skeleton Prototype V5.1 Build Guide](specs/Skeleton%20Prototype%20V5.1%20Build%20Guide.md). Monster8 pins/endstops/currents: [`klipper/printer.cfg`](klipper/printer.cfg) only. Arduino keys/MPU/gate: [`firmware-arduino/src/pins.h`](firmware-arduino/src/pins.h). Cartesian `[stepper_z]` in `printer.cfg` is a **dummy** on unused EXP1 pins — do **not** attach a motor.

1. Flash Monster8 with Klipper firmware; copy [`klipper/printer.cfg`](klipper/printer.cfg) to `~/printer_data/config/printer.cfg` on the Pi.
2. Set `[mcu] serial` to your USB ID: `ls /dev/serial/by-id/usb-Klipper_*`
3. Install and start Moonraker (default `http://127.0.0.1:7125`).
4. Deploy configs with `sudo bash deploy/install.sh`; set `klipper.conf` `enabled=true` in `/etc/braillatron/`.
5. `braillatron-ui` connects to Moonraker for emboss G-code, homing, and M112 on freefall; `braillatron-sentinel` polls Klipper endstops when GPIO limit paths are empty.

Factory diagnostics: launch **Factory Test** from the app list (PIN `1234` when `dev_mode=false` in `ui.conf`).

## Wi‑Fi on the Pi

Production images use **DietPi ifupdown + wpa_supplicant** on `wlan0` — not NetworkManager. Bootstrap configures this via `deploy/os/setup-dietpi-networking.sh`. On-board Wi‑Fi/Bluetooth silicon is whatever the **Orange Pi 3B board revision ships**; this repo does not pin a module PN.

| Task | How |
| --- | --- |
| Join Wi‑Fi from the device | Home screen → **Network and Devices** → type SSID and password on a USB QWERTY keyboard → **Enter** |
| Pre-provision before bootstrap | `sudo bash deploy/os/setup-wifi-credentials.sh 'SSID' 'password'` over SSH, or DietPi `dietpi-wifi.txt` on the SD boot partition |
| Check connection | Menu → **Quick Status** (announces SSID), or `wpa_cli -i wlan0 status` over SSH |
| Ethernet-only bench | `BRAILLATRON_WIFI_BOOT=0` when running `setup-dietpi-networking.sh` |

Full stack details, boot-timing notes, and troubleshooting: [Pi SD Image Guide — Wi‑Fi and network connectivity](specs/Pi%20SD%20Image%20Software%20Build%20Guide.md#wi-fi-and-network-connectivity).

Bluetooth speaker pairing is separate (**Pair Bluetooth** app / Settings → **Pair Bluetooth speaker**); see the Pi guide **Audio output** section.

## Troubleshooting

| Symptom | Fix |
| --- | --- |
| `keyboard: no input sources available` | Set `evdev_enabled=true` in `keyboard.conf` |
| `evdev: no suitable input device found` | Plug in a keyboard; check `ls /dev/input/event*`; ensure F and J keys exist on the device |
| `evdev: unable to open … Permission denied` | Add your user to the `input` group and re-login, or run from a session with input access |
| `EVIOCGRAB failed` | Set `evdev_grab=false`, or run on a console without a competing grab |
| Chords do nothing | Release all dot keys to commit; run `./braillatron-host-chord-test` |
| Chords fire but no letters | Rebuild with `BRAILLATRON_LIBLOUIS=1` and install `liblouis-devel`; run `./braillatron-liblouis-test`, or use `./deploy/os/braillatron-bench-console.sh` |
| Build fails: `vosk_api.h: No such file` (Pi) | Run full `sudo bash deploy/install.sh` (auto-installs libvosk on aarch64) or `sudo braillatron-install-vosk-lib` |
| STT / Transcriber unavailable (Pi) | Check model dir: `ls /data/braillatron/vosk-models/`; run `sudo braillatron-install-vosk-model`; confirm `vosk_model_path` in `ui.conf` |
| Remote display pairing always fails | After 5 wrong codes, displayd locks for 10 min. Run `sudo systemctl restart braillatron-displayd`, then `sudo braillatron-show-pairing-code` — use that code within 5 minutes (each new code invalidates the previous one) |
| Arduino and USB keyboard both connected | Both inputs are processed independently; expect duplicate events if you use both at once |
| Arduino messages on startup | Expected; `allow_missing_arduino=true` keeps the daemon running |

## Firmware (Arduino Micro)

Build and flash the co-processor firmware with [arduino-cli](https://arduino.github.io/arduino-cli/). Full steps: [firmware-arduino/README.md](firmware-arduino/README.md).

```bash
arduino-cli core update-index
arduino-cli core install arduino:avr
make -C firmware-arduino compile
make -C firmware-arduino upload PORT=/dev/ttyACM1
```

Protocol definitions are shared with the Pi daemons in [shared/](shared/) — edit `shared/protocol.h` before changing firmware or daemon parsers.

## Next steps

- **Pi deployment** — [Pi SD Image Software Build Guide](specs/Pi%20SD%20Image%20Software%20Build%20Guide.md)
- **connectd bring-up** — [Connectivity Follow-Up Checklist](specs/Connectivity%20Follow-Up%20Checklist.md)
- **Architecture** — [Master Software Architecture V9](specs/Master%20Software%20Architecture%20V9.md) (software). Wiring: [V5.1 Build Guide](specs/Skeleton%20Prototype%20V5.1%20Build%20Guide.md) + `pins.h` + `printer.cfg`. Open bench work: [Hardware Bring-Up To-Do](specs/Hardware%20Bring-Up%20To-Do.md).
- **Serial protocol** — [shared/protocol.md](shared/protocol.md)
- **Firmware** — [firmware-arduino/README.md](firmware-arduino/README.md) (compile and flash with arduino-cli)
