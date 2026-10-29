---
name: verify-braillatron
description: Map a Braillatron code change to the host self-test that actually links it, require an assertion for the new behavior, and verify on the Pi when runtime behavior changes. Use when implementing, fixing, or reviewing code in this repository, when running make check, self-tests, or firmware compile, or when claiming a change is correct.
---

# Verify a Braillatron change

`make check` runs every registered binary. A passing run does not mean the behavior you edited is asserted. `braillatron-ui-test` only checks that host startup reports missing hardware.

## Before calling a change done

1. From the repo root, after the edit:

```bash
python3 mobile-braille-embosser/scripts/which-tests.py
```

2. Run every command under `host command`.

3. Open each `assertion:` file. If the new behavior is not asserted, add an assertion that fails when it is wrong, then rerun that binary.

4. `proof: none` or `proof: partial` means the host suite does not cover every edited file. UI session behavior (focus, menus, chords, speech) usually has no focused test. Say that plainly.

5. `firmware: yes` means `make firmware` must succeed. That proves the Micro sketch builds, not that pins or the freefall ISR work. `firmware-arduino/firmware-arduino.ino` must call `braillatron_setup()` and `braillatron_loop()`. The sketch in `firmware-arduino/experiments/` is not the co-processor.

6. If `runtime:` lists a binary, or the change is under `deploy/`, `config/`, or firmware, and `pi env: present`, deploy and retest on the Pi. If `pi env: missing` or the Pi is unreachable, finish the host commands and say device proof did not happen.

7. In the handoff, name the command, the pass or fail line, and what is still unproved.

## What host tests do not prove

- Speech, BRLTTY, Vosk, HDMI, GPIO, motors, freefall, or the Arduino USB link
- Live YouTube, Gmail, weather, radio, podcast, or library calls. Those tests stub the subprocess
- Braille translation, unless `make check-liblouis` passed. On the Pi, a build without `BRAILLATRON_LIBLOUIS=1` shows `?` for braille input
- Menu flow and key handling, unless that app's self-test calls them

## Pi deploy

Read `PI_HOST`, `PI_SSH_USER`, `PI_SSH_PASS`, `REMOTE_DISPLAY_URL`, and `REMOTE_DISPLAY_PAIRING` from `mobile-braille-embosser/.cursor/pi.local.env`. Do not print the password or copy it into the repo.

Confirm the tree:

```bash
ssh "$PI_SSH_USER@$PI_HOST" 'ls -d ~/braillatron/mobile-braille-embosser ~/mobile-braille-embosser 2>/dev/null'
```

Sync source only. Exclude `braillatron-*`, `*.o`, `*.d`, and `firmware-arduino/build/`. Build on the Pi. Never copy binaries built on this machine.

UI and connectd only, and nothing under `deploy/` changed (this does not overwrite `/etc/braillatron`):

```bash
cd "$PI_TREE/daemon-dietpi"
make clean braillatron-ui braillatron-connectd \
  BRAILLATRON_LIBLOUIS=1 BRAILLATRON_A11Y=1 BRAILLATRON_DISPLAY=1
sudo cp braillatron-ui braillatron-connectd /usr/local/bin/
sudo systemctl restart braillatron-ui braillatron-connectd braillatron-displayd
```

`braillatron-displayd`, `braillatron-sentinel`, deploy units, or config files — back up `/etc/braillatron` first. `make install` replaces those configs with repo defaults; restore local `keyboard.conf`, `hardware.conf`, and `telemetry.conf` afterward.

```bash
sudo cp -a /etc/braillatron "/etc/braillatron.bak.$(date +%F)"
cd "$PI_TREE/daemon-dietpi"
sudo make BRAILLATRON_A11Y=1 BRAILLATRON_DISPLAY=1 BRAILLATRON_LIBLOUIS=1 clean all
sudo make install
sudo systemctl restart braillatron.target
```

On a read-only root, `sudo braillatron-remount-rw` before the build and `sudo braillatron-remount-ro` after `sync`.

Flash the Micro only when the user wants that: `make -C mobile-braille-embosser/firmware-arduino upload PORT=...`. Compile does not flash.

## UI check on the device

Open `REMOTE_DISPLAY_URL` in the browser. Pair with `REMOTE_DISPLAY_PAIRING`. Click the display so keys reach the page. Exercise the changed app only.

- F D S J K L — braille dots 1–6
- Arrows — D-pad
- Enter, Backspace
- Backtick — app menu

Then `sudo braillatron-verify-install` and `journalctl -u braillatron-ui -b --no-pager | tail -20`.

Motors may be unwired. Do not fail a UI change only because motion hardware is absent. Do fail it when the screen, speech, or edited logic is wrong.

## Registry

`make check` runs `make check-registry` first. A new `*_self_test.cpp` must be linked from `CHECK_TEST_BINS` in `daemon-dietpi/make/objects.mk`, except the liblouis test, which is `make check-liblouis` only.
