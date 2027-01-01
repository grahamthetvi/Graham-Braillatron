# Embosser firmware

> **None of this has run on a real board or motor.** It has run only on simulated ones. Try it first on loose motors, in the order the [Embosser Skeleton Build Guide](../specs/Embosser%20Skeleton%20Build%20Guide.md#part-6-firmware) gives. USB and Wi-Fi have been compiled, but the simulated chip has neither, so they are untested.

This is for [version 3](../mechanical/Version%203%20Proposal.md) of the machine. It still builds for version 2, which is [archived](../mechanical/archive/printed-v2/README.md).

## Two versions of the machine

Everything builds for version 3 unless you add `EMBOSSER_VERSION=2`:

```bash
make spider                       # version 3, in spider/build/v3/
make spider EMBOSSER_VERSION=2    # version 2, in spider/build/v2/
make esp32                        # version 3
make esp32 EMBOSSER_VERSION=2     # version 2
```

**Never load one version's program on the other machine.** The dots would land in the wrong places, and the paper would feed four times too far or a quarter as far. The version 3 `bench` program says "version 3" when it starts. The ESP32-S3 program differs too: only version 3's asks for the [safety test](#the-safety-test-on-version-3). Load both boards with the same version.

| | Version 2 | Version 3 |
| --- | --- | --- |
| Wheel spacing | 26.5 mm | 50.5 mm |
| Left column waits | 4 cells | 8 cells |
| Carriage travel | 225 mm | 240 mm, which a full line uses completely |
| Paper moved by one feed motor turn | 31.75 mm | 127 mm |
| Press sensor stops reading clear | Up to two more steps, then everything stops | No more steps. The move waits, looks twice more, then everything stops. |
| Wheel sensors | One each | One magnetic sensor between them, for both |
| Safety test when switched on | None | The hood, then Stop |
| Motor numbers in `bench` | M3 to M7, as on the Spider V2.3 | M2 to M6, as on the Spider V3.0 |
| Wires to the motor drivers | 3.3 V, with the chip's pull-ups on | 5 V, with the pull-ups off |
| Feed motor reaches half current | About 2.9 s after the paper stops | About 0.7 s after |

## Not measured for version 3

These values only hold the place. The currents are the starting figures from the version 3 plan, the sensor angles come from its drawings, and the rest come from version 2. **A bench test must settle them** before the machine is used. Each is marked `UNMEASURED` in the code.

| What | Where | Why it may be wrong |
| --- | --- | --- |
| Motor currents | `emboss_machine.c` | Belt 0.85 A, feed 1.2 A, wheels 0.65 A, and press 1.05 A. No motor has been run with them. More current on the press means a harder push into a jam. |
| Speeds, settling time, and press timing | `emboss_cycle.c` | The wheels, head, and press all weigh something different. |
| The angles at which each magnet is seen | `emboss_motion.c` | They come from the 3D model and the version 3 plan, not from a real magnet. The rule that no wheel turns while the die is down is only as good as the die-up sensor. |
| Which way each wheel motor turns | `emboss_machine.c` | If one is backward, every letter is wrong. |
| Paper moved by one feed motor turn | `emboss_steps.h` | 127 mm is the design figure. |

Also check that half current still holds the paper. The feed motor now drives the shaft directly, so it holds with a quarter of the force it had through version 2's belt.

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
| `emboss_wire` | The one wire to each motor driver on version 3's board, where the drivers run at 5 V |
| `emboss_machine` | The whole motor board: messages, motor power, sensors, drivers, and holding current |
| `emboss_bench` | Typed commands for trying loose motors |
| [`spider/`](spider/) | The Spider's own pins, clocks, and timers, and the build |
| `emboss_radio` | The ESP32-S3 side of the link. Sends one page at a time, repeats it if asked, and notices lost messages. |
| `emboss_station` | The rest of the ESP32-S3: buttons, beeper, pulse pad, jobs, and the status page |
| `emboss_inbox` | Sorts what comes over USB into files and `BRFSET` lines, and refuses files that are not braille |
| `emboss_spool` | Keeps one file in flash while it prints, then wipes it |
| [`esp32/`](esp32/) | The ESP32-S3's own pins, flash, USB, Wi-Fi, and web page, and the build |
| `emboss_sim` | The simulated machine that the tests use |
| `emboss_spider` | The Spider side. Heartbeat, motor supply, faults. |

## Column order

Wheel B is on the right, so it reaches each cell first and makes dots 4, 5, 6. Wheel A makes dots 1, 2, 3 of the same cell after another 48 mm, which is eight cells. At every stop one press does the right column of cell *n* and the left column of cell *n* − 8. On version 2 it is 24 mm and four cells.

## Timing

"The pins are clear" means that the press is out of the way. In version 2 the pins rise into the paper. In version 3 the die comes down onto them.

`emboss_cycle` sits between the pipeline and the step pulses. At each stop:

1. The pins are clear, so the carriage and both wheels start together. The press turns slowly.
2. Once they have stopped and settled, the press goes fast through the paper.
3. The next stop starts only when the sensor shows the pins are clear again.

At the end of a line, the carriage returns while the wheels turn to blank. Their zeros are checked, and then the paper feeds. A sensor that disagrees, or a move that is late, is fault `motion`, and the page is printed again.

With version 2's design figures (24 V, 40 mm carriage motor, 20 ms to settle), the simulated machine takes:

| One line | Version 2 | Version 3 |
| --- | --- | --- |
| 33 cells of sample text | 4.33 s | 4.61 s |
| 33 full cells | 4.62 s | 5.31 s |
| Average over a mixed page | 4.47 s | 4.92 s |

Version 3 needs up to four more presses a line, because its left column waits longer. It also checks both wheels at the end of each line. The goal is about 5 s. These figures have not been measured on a machine, and version 3's will change once its own speeds are known.

`emboss_motion` supplies the functions in `emboss_board`, such as `move`, `press`, `pins_clear`, and `home`.

## Motor control

- **Pulses.** Each motor has its own alarm on a 10 MHz clock. Every step time is worked out from the start of the move, so rounding never adds up.
- **The press** never needs to stop between cells. It slows through the clear part only as much as the carriage needs, then crosses the paper at full speed.
- **Finding zero.** The press goes first, then the wheels, then the carriage. The press and wheels find both edges of their notch and stop in the middle.
- **Messages** are read all the time, even in the middle of a move. A heartbeat counts at once. Cells wait in a queue that holds a full page.
- **Motor power.** The motors cannot be switched on until the supply is steady, all five drivers have confirmed their settings, clear-fault has come (Go), and a heartbeat follows.

## Version 3's sensors

Both wheels share one magnetic sensor, on X-MIN. Each wheel has one magnet, and at blank both magnets are well away from the sensor.

- **Finding zero.** Wheel A turns until its magnet passes, then turns back to blank. That is 1,000 steps for wheel A and 600 the other way for wheel B, out of 3,200 in a turn. If the other wheel's magnet is in the way, that wheel first moves a quarter turn.
- **After every line,** each wheel in turn shows its magnet and goes back to blank, while the carriage returns. A magnet more than 32 steps from its place is fault `motion`. A slipped motor is off by at least 64.
- **The die-up sensor,** on Z-MIN, must let go before the die can reach the paper. Finding zero refuses one that lets go later.
- **The motor supply wire.** The Spider pulls this pin down for a moment before each reading, so that a wire that has come off reads as no power. This has only been compiled. The simulated machine does not have this pin.

## Version 3's 5 V motor drivers

The Spider V3.0 runs its drivers' logic at 5 V. The V2.3 used 3.3 V. [FYSETC's circuit diagram](https://github.com/FYSETC/FYSETC-SPIDER/tree/main/hardware/V3.0) shows each driver's serial wire going straight to the main chip through 100 Ω.

- **No pull-ups on those wires.** The chip can take 5 V on these pins only while its own pull-ups are off ([ST's data sheet](https://www.st.com/resource/en/datasheet/stm32f446mc.pdf), note 7 under "General operating conditions"). The chip holds each wire high itself, except while it listens for an answer.
- **The two ends never drive a wire at once.** After an answer, the chip waits until the driver has let go.
- **The sensors keep their pull-ups.** They only ever pull their wires to ground. Never connect 5 V to a sensor's signal wire.

`emboss_wire_test` checks this against a pretend driver. Two things about the board still need a bench test:

- **The chip's signal is a little low for the drivers.** It sends about 3.3 V. At 5 V, the driver's data sheet promises to read a high only from 3.5 V. Klipper's settings for this board send it the same way, so it will probably work. In `bench`, run `drivers` 50 times with motor power on. If a driver ever fails to answer, stop and fix that first. The motors can't be switched on until all five answer.
- **Nothing holds the drivers off while the board starts.** On the V3.0, the wires that switch the drivers off go through buffer chips, and nothing sets them until the program runs. With loose motors and motor power on, press the board's reset button several times. No motor should move or hold.

## The safety test on version 3

Each time version 3 is switched on, it asks for this test and prints nothing until it passes. Files wait.

1. Press Go. When the machine is ready, it gives one long pulse and one short.
2. Lift the hood. The motors must lose their power. Shut the hood and press Go.
3. It gives one long pulse and two short. Press Stop. The motors must lose their power. Release Stop and press Go.

If the motors get their power back before anyone presses Go, the test fails. The machine then gives two long pulses and prints nothing until it is switched off. Unplug it and have the safety wiring checked.

**What this test cannot do:**

- It sees only whether the motors have power. It cannot tell the hood from Stop, so pressing Stop twice also passes.
- It has no clock. A machine left on for days asks only once, so switch it off each night.

## Building for the Spider

This needs `gcc-arm-none-eabi` and `libnewlib-arm-none-eabi`.

```bash
make spider
```

It makes `firmware.bin` in `spider/build/v3/bench/`, `slow/`, and `fast/`. For version 2, see [above](#two-versions-of-the-machine). The build guide says which to use when, and how to load it.

Speeds, currents, and motor directions are in `emboss_machine.c`. Pins are in `spider/board.c`. They come from FYSETC's V2.x table and match Klipper's settings for this board.

## Building for the ESP32-S3

This needs PlatformIO (`pip install platformio`). The first build downloads about 2 GB.

```bash
make esp32
```

For version 2, add `EMBOSSER_VERSION=2`. The build guide says how to load it, set up Wi-Fi, and send a file. Pins are at the top of `esp32/src/main.cpp`.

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
- The `bench` program does not check that the press is clear, so that loose motors can be tried without sensors. Never use it on an assembled machine.
- The paper motor has no sensor, so a slipped paper feed is not noticed.
- A driver that loses its settings while motor power stays on is noticed only at the next homing.

## Tests

From this directory, or from the repository root (after the daemon check):

```bash
make check
```

It runs every test twice, once for each version of the machine.

`emboss_pipeline_test` drops every dot where the wheels really are and reads the sheet back. `emboss_link_test` runs both boards against each other and stops the machine at every press of a page. `emboss_steps_test` checks step counts, including 40 pages of paper feed. `emboss_cycle_test` runs a simulated machine: it checks that nothing moves while the pins may be in the paper, that a full line takes under 5 seconds, and that a stuck or unplugged sensor or a missed step stops the job.

`emboss_machine_test` goes one level lower. Its pretend machine gets only step pulses and gives back only what the sensors would see. The real ESP32-S3 page code sends it whole pages. It presses Stop at 60 moments of a page, unplugs the link and every sensor, makes motors slip, and takes drivers away. It also closes the press on each moving motor, and starts the carriage at the far end of the rail. For version 3 it starts the wheels with a magnet in the way, makes a wheel slip, and moves the die-up sensor. `emboss_bench_test` types the bench commands.

`emboss_station_test` runs both boards' programs together, with the relay, Stop, and the buttons. It holds Go at the wrong moments, damages messages, cuts one wire of the link, and reads every beep. For version 3 it also passes and fails the safety test. `emboss_files_test` checks the file checks and the flash store, including power cuts. `emboss_wire_test` checks the wire to a motor driver, with a wire that sags, a damaged answer, and an empty socket.

To check the register addresses against ST's own header, run `make -C spider check-registers CMSIS=/path/to/headers`.
