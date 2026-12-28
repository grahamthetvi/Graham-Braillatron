# Embosser firmware

> **None of this has run on a real board or motor.** It has run only on simulated ones. Try it first on loose motors, in the order the [Embosser Skeleton Build Guide](../specs/Embosser%20Skeleton%20Build%20Guide.md#part-6-firmware) gives. USB and Wi-Fi have been compiled, but the simulated chip has neither, so they are untested.

This matches version 2 of the machine. [Version 3](../mechanical/Version%203%20Proposal.md#what-changes-in-the-firmware) needs new wheel spacing, travel, and feed numbers.

Host-testable C for the printer-only embosser: twin octagon wheels and one press. It takes a North American BRF job, fits it to the sheet, and turns each cell into carriage, wheel, press, and paper moves. The motor board is a FYSETC Spider, and one ESP32-S3 handles Wi-Fi and USB. Motor output is a struct of function pointers (`press`, `travel_x`, `feed_y`, `set_enable`, `home`).

## Files

| File | Job |
| --- | --- |
| [`embosser_head.h`](../shared/embosser_head.h) | Wheel spacing, column order, line length, page length |
| [`print_contract.h`](../shared/print_contract.h) | The BRF table, cell pitch, line advance, and status words, shared with the notetaker |
| [`embosser_link.h`](../shared/embosser_link.h) | Messages between the two boards |
| `emboss_job` | Reads BRF. Wraps long lines at a word and starts a new page after 27 lines. |
| `emboss_pipeline` | Decides each stop and press, homes first, and ejects a spoiled sheet |
| `emboss_steps` | Turns moves into step counts for sockets M3 to M7 |
| `emboss_cycle` | Times the carriage, wheels, press, and paper together, and checks the sensors |
| `emboss_motion` | Makes the step pulses, turns the press, finds zero, and stops everything if the pins are in the way |
| `emboss_tmc2209` | Sets up the motor drivers and checks their answers |
| `emboss_machine` | The whole motor board: messages, motor power, sensors, drivers, and holding current |
| `emboss_bench` | Typed commands for trying loose motors |
| [`spider/`](spider/) | The Spider V2.3's own pins, clocks, and timers, and the build |
| `emboss_radio` | The ESP32-S3 side of the link. Sends one page at a time, repeats it if asked, and notices lost messages. |
| `emboss_station` | The rest of the ESP32-S3: buttons, beeper, pulse pad, jobs, and the status page |
| `emboss_inbox` | Sorts what comes over USB into files and `BRFSET` lines, and refuses files that are not braille |
| `emboss_spool` | Keeps one file in flash while it prints, then wipes it |
| [`esp32/`](esp32/) | The ESP32-S3's own pins, flash, USB, Wi-Fi, and web page, and the build |
| `emboss_sim` | The simulated machine that the tests use |
| `emboss_spider` | The Spider side. Heartbeat, motor supply, faults. |

## Column order

Wheel B is on the right, so it reaches each cell first and makes dots 4, 5, 6. Wheel A makes dots 1, 2, 3 of the same cell after another 24 mm, which is four cells. At every stop one press does the right column of cell *n* and the left column of cell *n* − 4.

## Timing

`emboss_cycle` sits between the pipeline and the step pulses. At each stop:

1. The pins are clear, so the carriage and both wheels start together. The press turns slowly.
2. Once they have stopped and settled, the press goes fast through the paper.
3. The next stop starts only when the sensor shows the pins are clear again.

At the end of a line, the carriage returns while the wheels turn to blank. Their zeros are checked, and then the paper feeds. A sensor that disagrees, or a move that is late, is fault `motion`, and the page is printed again.

With the design figures (24 V, 40 mm carriage motor, 20 ms to settle), the simulated machine takes 4.33 s for 33 cells of sample text and 4.62 s for 33 full cells. The goal is under 5 s. These figures have not been measured on a machine.

`emboss_motion` supplies the functions in `emboss_board`, such as `move`, `press`, `pins_clear`, and `home`.

## Motor control

- **Pulses.** Each motor has its own alarm on a 10 MHz clock. Every step time is worked out from the start of the move, so rounding never adds up.
- **The press** never needs to stop between cells. It slows through the clear part only as much as the carriage needs, then crosses the paper at full speed.
- **Finding zero.** The press goes first, then the wheels, then the carriage. The press and wheels find both edges of their notch and stop in the middle.
- **Messages** are read all the time, even in the middle of a move. A heartbeat counts at once. Cells wait in a queue that holds a full page.
- **Motor power.** The motors cannot be switched on until the supply is steady, all five drivers have confirmed their settings, clear-fault has come (Go), and a heartbeat follows.

## Building for the Spider

This needs `gcc-arm-none-eabi` and `libnewlib-arm-none-eabi`.

```bash
make spider
```

It makes `firmware.bin` in `spider/build/bench/`, `slow/`, and `fast/`. The build guide says which to use when, and how to load it.

Speeds, currents, and motor directions are in `emboss_machine.c`. Pins are in `spider/board.c`. They come from FYSETC's V2.x table and match Klipper's settings for this board.

## Building for the ESP32-S3

This needs PlatformIO (`pip install platformio`). The first build downloads about 2 GB.

```bash
make esp32
```

The build guide says how to load it, set up Wi-Fi, and send a file. Pins are at the top of `esp32/src/main.cpp`.

- **Two tasks.** One runs `emboss_station` every 5 ms, so nothing slow can delay the heartbeat. The other handles USB, Wi-Fi, and flash.
- **USB** holds the computer back when it cannot take more. Arduino's own USB code drops characters instead, so `platformio.ini` replaces that one function.
- **Echoes.** Some computers echo what a serial port says. The board ignores its own lines, or it would print its answers, answer, and print again.
- **The web page** takes files only from itself, not from other web sites. Nothing over the network can cancel a job, clear a fault, or act as Go.
- **`pio run -d esp32 -e emulator`** makes a version for Espressif's QEMU, with files and buttons over the serial port. QEMU 9.0.0 also needs one ESP-IDF check skipped, because it does not model unused memory-map entries.

## After a stop

A stop, a missed heartbeat, or a jam leaves some cells with only one column, and a half cell reads as a different letter. Clearing the fault moves nothing. The next command homes the press, the wheels, and the carriage, in that order, and ejects the sheet. The ESP32-S3 then sends the whole page again. After a paper fault nothing is ejected, because the new paper was loaded by hand.

If the stop came while the paper was moving, or someone moved the paper by hand, the page top is no longer known. Someone has to line the paper up again before pressing Go.

## Known limits

- If a message is lost on the wires between the boards, the page finishes with the mistake on it. The count at its end then gives fault `motion`, and Go prints it again.
- Wi-Fi joins ordinary networks with a name and a password. It cannot use a personal sign-in (WPA-Enterprise).
- `emboss_steps` on its own runs the press and wheels one after the other. `emboss_cycle` overlaps them.
- The speeds in `emboss_cycle_design` are calculated. Start with the `slow` build, which halves them.
- The paper motor has no sensor, so a slipped paper feed is not noticed.
- A driver that loses its settings while motor power stays on is noticed only at the next homing.

## Tests

From this directory, or from the repository root (after the daemon check):

```bash
make check
```

`emboss_pipeline_test` drops every dot where the wheels really are and reads the sheet back. `emboss_link_test` runs both boards against each other and stops the machine at every press of a page. `emboss_steps_test` checks step counts, including 40 pages of paper feed. `emboss_cycle_test` runs a simulated machine: it checks that nothing moves while the pins may be in the paper, that a full line takes under 5 seconds, and that a stuck or unplugged sensor or a missed step stops the job.

`emboss_machine_test` goes one level lower. Its pretend machine gets only step pulses and gives back only what the sensors would see. The real ESP32-S3 page code sends it whole pages. It presses Stop at 60 moments of a page, unplugs the link and every sensor, makes motors slip, and takes drivers away. `emboss_bench_test` types the bench commands.

`emboss_station_test` runs both boards' programs together, with the relay, Stop, and the buttons. It holds Go at the wrong moments, damages messages, cuts one wire of the link, and reads every beep. `emboss_files_test` checks the file checks and the flash store, including power cuts.

To check the register addresses against ST's own header, run `make -C spider check-registers CMSIS=/path/to/headers`.
