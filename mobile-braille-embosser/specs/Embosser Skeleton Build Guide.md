# Embosser Skeleton Build Guide

**This is the project's default build:** the printer-only Braillatron embosser. It accepts a braille file (`.brf`) over USB or Wi-Fi and embosses it on tractor-fed paper. It has no braille keyboard, screen, or speech.

Building the full notetaker with keys and apps instead? Use the [Skeleton Prototype V5.1 Build Guide](Skeleton%20Prototype%20V5.1%20Build%20Guide.md). The parts lists are different, so do not mix them.

> **This guide is for version 2, now [archived](../mechanical/archive/printed-v2/README.md).** [Version 3](../mechanical/Version%203%20Proposal.md) is being designed to use far fewer parts. Don't buy parts from this list until it is settled.

> **Status, December 2026:** designed, not built. The firmware for both boards is written, but it has run only on simulated machines, never on a real board or motor. Do not power the motors on the assembled machine until Part 6 says so. The 30 N per dot behind every motor and beam size is an assumption, so start with Stage 1.

## Where each answer lives

| Topic | Source |
| --- | --- |
| Why the machine looks like this, pictures, safety review | [Embossing Head Design Exploration](../mechanical/Embossing%20Head%20Design%20Exploration.md) |
| Every part, cut, screw, and assembly step | The **Build it** tab of the [3D model](https://claude.ai/artifact/XQTyAhsZALr7VTEjXjr1hB). It is private, so ask the project lead for access. |
| Motor, beam, and speed math | [`head_analysis.py`](../mechanical/analysis/head_analysis.py) |
| Wiring, boards, bring-up order, and firmware needs | **This guide** |
| The braille file and status messages | [`print_contract.md`](../shared/print_contract.md) |
| Wheel spacing, line length, and page length | [`embosser_head.h`](../shared/embosser_head.h) |
| Messages between the two boards | [`embosser_link.h`](../shared/embosser_link.h) |

Where this guide and the 3D model disagree about a part or a dimension, the model wins. Tell the project lead so both can be corrected.

---

## Part 1: What it is made of

| Job | Part | Count |
| --- | --- | --- |
| Turn each wheel to a dot pattern | NEMA 14 stepper, 35 × 35 × 34 mm, 0.8 A | 2 |
| Press both wheels up into the paper | NEMA 17 stepper, 40 mm body, 1.5 A | 1 |
| Feed the paper | NEMA 17 stepper, 40 mm body, 1.5 A | 1 |
| Move the carriage | NEMA 17 stepper, 40 mm body, 1.5 A | 1 |
| Drive the motors | FYSETC Spider V2.3 with 5 TMC2209 drivers | 1 |
| Receive files over USB and Wi-Fi | ESP32-S3 development board | 1 |
| Power everything | Certified, enclosed 24 V DC desktop supply, 3.75 to 4 A, such as Mean Well GST90A24-P1M | 1 |
| Power the electronics | Insulated 24 V to 5 V step-down converter, 3 A, input rated for at least 30 V | 1 |
| Zero the wheels and the press | TCST1103 slotted optical sensor | 3 |
| Zero the carriage | KW11 micro switch | 1 |
| See the edge of the paper | TCRT5000 reflective sensor | 1 |
| Cut motor power | 40 mm red latching stop button with two normally closed contacts | 1 |
| Cut motor power when a window is off or a feed cover is open | Micro switch with a lever, 10 A at 30 V **DC** | 4 |
| Keep the motors off until someone presses Go | Two-pole relay and socket, contacts rated at least 10 A at 30 V DC, 24 V DC coil rated by its maker for continuous use, with a diode across the coil | 1 |
| Stop leftover charge from holding the relay in | Schottky diode, 8 A or more, 45 to 60 V, in the motor wire after the relay | 1 |
| Limit voltage spikes when the motors stop hard | 5KP24A surge diode, across the motor board's power terminals | 1 |
| Turn the machine off | Latching rocker switch rated at least 10 A at 30 V **DC** | 1 |
| Protect the wiring | 4 A slow-blow fuse (all power), 1 A slow-blow fuse (electronics), both 32 V DC or more | 1 each |
| Local controls | Momentary buttons for Paper, Go, and Info, plus a small beeper. Go has two separate poles. | 3 + 1 |
| Let the user feel the status | Flat coin vibration motor, 10 × 3 mm, 3 V DC, with leads (BOJACK, already bought), under a soft-mounted pad | 2 |
| Connect a computer | Panel-mount USB socket, with its 5 V wire cut and insulated | 1 |
| Enclose the electronics | Filament rated UL 94 V-0 at the printed wall thickness, for the power box, its lid, and the control panel | |

There is **no battery**. The machine does not need to be portable.

Frame, printed parts, bearings, belts, and screws are on the shopping list in the 3D model's Build it tab.

**Why 24 V.** Motors lose strength as they speed up, and a higher voltage holds that off. It lets the press and carriage move fast enough for a full line in under 5 seconds. The [design note](../mechanical/Embossing%20Head%20Design%20Exploration.md#speed-and-reliability-strategy) has the numbers. An earlier version of this guide used 15 V, so do not mix parts from the two lists.

**Check every part for 24 V DC.** A switch's DC rating is often much lower than its AC rating. Read the DC line on the data sheet for the stop button, relay, power switch, and all four guard switches. Fuses must be marked 32 V DC or more.

**Use the current 3D model.** Its list has shown the 40 mm carriage motor and the 24 V parts since December 24, 2026. An older copy or printout shows a 34 mm motor and 15 V parts, so don't buy from it.

**Check the printer's bed.** The control panel and its body are 232 mm long in the December 24 model.

**Do Stage 1 before you print or cut anything.** The model's paper path is finished, but the pin width, dot size, and cell spacing wait for the one-dot test and for braille readers.

**Do not buy a bigger supply or fuse.** Small stop buttons are often rated for only 4 to 5 A with motors. By calculation the whole machine peaks at about 80 W, or 3.4 A at 24 V, and less than that goes through the stop button. A 3.75 A supply and a 4 A fuse keep a fault closer to what the button can break. Measure the real current to confirm it.

---

## Part 2: Power wiring

```
[wall] ──► [24 V desktop supply]
                  │
             [DC inlet]
              +       −
              │       └──► common ground (Spider PWR IN −, converter −) and the metal frame
         [4 A fuse]
              │
       [power switch]
              │
              ├──► [left cover switch] ──► [right cover switch] ──► [stop button, both contacts in series] ──┐
              │                                                                                              │
              │      ┌───────────────────────────────────────────────────────────────────────────────────────┘
              │      └──► [front window switch] ──► [rear window switch] ──► [relay] ──► [Schottky diode] ──► Spider PWR IN + (five motors)
              │
              └──► [1 A fuse] ──► [24 V to 5 V converter] ──► USB 5 V ──► ESP32-S3
                                                                    └──► Spider USB (logic only)
```

**What the relay does.** Its coil is fed only from the wire after the rear window switch. That feed goes through either the relay's own second contact or one pole of the Go button. When Stop, a cover switch, a window switch, or the power switch opens, the relay drops out and is meant to stay out. Closing the switch again should do nothing until someone presses Go. Its limit: if someone is holding Go down while Stop is released or a feed cover is closed, the relay pulls in straight away.

**What the Schottky diode does.** The Spider stores some charge. Without the diode, that charge can flow back through the relay's own contact and hold the coil in after Stop. By calculation that could last from under 0.1 second to about 3 seconds, depending on the board. Releasing Stop in that time would power the motors again without Go. The diode is meant to block that path. Its striped end faces the Spider. It gets warm, so keep it 10 mm from plastic and other wires.

**What the surge diode does.** When the carriage stops hard, its motor sends energy back to the Spider. Stop at full speed is the worst case, and by calculation it could pass the board's 28 V limit. The surge diode is meant to limit that. It goes across PWR IN, striped end to +.

So the motors have no power each time the machine is switched on. **Press Go once to make it ready.**

Rules that keep the stop button working:

1. **PWR IN + is reached only through both cover switches, the stop button, both window switches, and the relay.** No bypass wire or program may stand in for any of them, and the relay never replaces the stop button's own contacts.
2. **Leave BED IN empty.** It is for a heated bed.
3. **Leave the 24V / 48V / GND plug beside motor sockets M1 and M2 empty.** On the V2.3 diagram it is a separate supply for those two sockets. This build uses M3 to M7 instead.
4. **Set the Spider's 5 V jumper to USB5V, not DC5V.** Fit one position only. The board's logic then stays on when Stop is pressed, and no motor power is needed to keep it running.
5. **Set the converter to 5.0 to 5.1 V and check it with a multimeter before it touches either board.**
6. **Do not use the 5 V pins on the Spider's Pi header.** The ESP32-S3 already has its supply.

These rules were read from FYSETC's [V2.3 wiring and pinout diagrams](https://github.com/FYSETC/FYSETC-SPIDER). Other versions of the board differ. Check the diagram for the board in your hand before you connect anything. The same page lists 28 V as the highest input. That leaves only 4 V to spare, so measure the supply before you connect it, and never use one with an adjustable output.

### Running the wires

- Use 18 AWG for the motor supply. Keep the button and sensor wires away from it.
- **Keep the wire going out to Stop apart from the wire coming back from the rear window switch.** Give each its own sleeve and its own hole. If those two rub through and touch, Stop and both window switches are bypassed, and nothing shows it. The same goes for the wire to the left cover switch: if it touches any later wire in the chain, every switch between them is bypassed.
- Tie every wire down, clear of the carriage, belts, and wheels over their full travel. Follow the route in the model. The wire between the two cover switches runs along the five clips under the front bar. It goes in the lanes at the front, away from the sprockets. The paper feed motor's cable and the paper sensor's cable leave through their own hole at the front of the left side plate.
- Connect the metal frame to minus at **one** point beside the inlet, on bare metal. A bare + wire that touches the frame should then make the supply cut out or blow a fuse. This supply can switch off and on by itself over and over. If it does, unplug it and find the fault. Bond any metal part that paint or plastic insulates from the frame.

---

## Part 3: Motors, sensors, and buttons

### Motor sockets

| Socket | Motor | Starting current |
| --- | --- | --- |
| M1, M2 | Empty | |
| M3 | Carriage | 0.85 A, about 57 % of the motor's rating, so it runs cooler |
| M4 | Paper feed | 0.85 A, about 57 % |
| M5 | Wheel A, dots 1, 2, 3 | 0.56 A, about 70 % |
| M6 | Wheel B, dots 4, 5, 6 | 0.56 A, about 70 % |
| M7 | Press | 0.85 A, about 57 % |
| M8 | Empty | |

Run the press and carriage drivers in **SpreadCycle**, their high-torque mode. The quiet mode, StealthChop, is weaker at speed and can miss steps.

The firmware sets these currents itself, for 1.5 A and 0.8 A motors. The [heat estimate](../mechanical/Printed%20Parts%20Proposal.md#how-hot-the-motors-get) explains why. Change them in [`emboss_machine.c`](../firmware-embosser/emboss_machine.c) if your motors have other ratings.

This assignment is new and untested. [`emboss_steps.h`](../firmware-embosser/emboss_steps.h) uses the same socket numbers. Never plug in or unplug a motor while it has power.

### Sensors, on the Spider's six limit-switch sockets

| Socket | Signal | Notes |
| --- | --- | --- |
| X_MIN | Wheel A zero | Slotted sensor. It pulls the signal to ground when light passes through the notch. |
| Y_MIN | Wheel B zero | Same as X_MIN |
| Z_MIN | Pins clear, and press zero | Slotted sensor with a **wide notch** in its disc. Light passes only while the pins are clear of the paper. The middle of the notch is press zero. Unplugged must read "not clear". |
| X_MAX | Motor supply present | From PWR IN + through **75 kΩ**, with 10 kΩ and 100 nF from the input to ground. Use 1 % resistors. That gives about 2.8 V at 24 V, and 3.3 V at the board's 28 V limit. Measure 3.3 V or less before connecting it. **Do not use the 39 kΩ from the 15 V version:** it would put about 4.9 V on a 3.3 V pin. **Never connect 24 V to a board pin.** |
| Y_MAX | Paper edge | Reflective sensor, 20.6 mm ahead of the feed pins. It pulls the signal to ground when it sees paper. Once it sees no paper, at most one more 10 mm line feed is safe. |
| Z_MAX | Carriage zero | Micro switch, from the signal pin to ground, on its **normally closed** contact. Then a broken wire reads as "pressed" and the machine stops. This socket has a voltage-converting circuit, and a jumper sets its supply pin. Use only its signal and ground pins. |

**Set the limit-switch supply jumper to 3.3 V before you plug in a sensor.** The board can also put 5 V or 24 V on those supply pins. 24 V would destroy a sensor, and could reach the processor.

Each optical sensor's light needs its own resistor from the 3.3 V pin. Start with 150 Ω for a slotted sensor and 100 Ω for the paper sensor, and check them against the data sheet for the parts you bought. The firmware switches on the board's own pull-ups, so the signal wire needs none.

This assignment is proposed and untested. These inputs are shared with the drivers' DIAG pins, so leave the DIAG jumpers off.

### Buttons and beeper, on the ESP32-S3

| Signal | Pin | Notes |
| --- | --- | --- |
| Paper | GPIO4 | Switch to ground |
| Info | GPIO5 | Switch to ground |
| Go | GPIO6 | The second pole of the Go switch, to ground. It must not touch the relay pole, which carries 24 V. |
| Beeper | GPIO7 | Use a switched 5 V output, not a bare pin. High means on. |
| Pulse pad | GPIO15 | Two coin motors from 5 V, each through its own 27 Ω, ½ W resistor, switched together by a transistor with a diode across the motors. Never run them straight from a pin. The resistor assumes about 75 mA per motor, so measure 3.0 V or less across each one while it runs. |
| Link to the Spider | GPIO17, GPIO18 | Three wires to the Spider's Raspberry Pi plug: **GPIO17 to RX (PA10)**, **GPIO18 to TX (PA9)**, and ground. That plug also carries 5 V. Leave those pins empty. 115200 baud, frames in `embosser_link.h`. |
| Computer | GPIO19 (D−), GPIO20 (D+) | The rear USB socket, data wires only. On a DevKitC-1 this is the socket marked **USB**, not the one marked UART. |

These pins are proposed and untested. They are for an ESP32-S3-DevKitC-1. The buttons need no resistors, because the firmware switches on the board's own. The pins are set at the top of [`main.cpp`](../firmware-embosser/esp32/src/main.cpp).

### What the controls do

| Control | Press | Hold |
| --- | --- | --- |
| **Stop** | Cuts motor power directly, with no software involved | |
| **Paper** | Go to the top of the next page | |
| **Go** | Make the machine ready after it is switched on. After a stop, a jam, or running out of paper, print the interrupted page again from its top. | Cancel the job |
| **Info** | Beep and pulse the status | Emboss a status page: version, connection, network name and address, paper and fault state, and a line of full cells. Never the Wi-Fi password. |

Paper, Go, and Info are not safety stops. Only the red button is.

After Go is pressed, the machine must beep and wait at least 1 second before anything moves, so hands can move away.

### What the pulse pad says

The ribbed pad just behind Go shakes with the beeper, so a deaf-blind user can follow what the machine is doing. It is not a button.

| Pulse | Meaning |
| --- | --- |
| One long pulse, at least 1 second | About to move |
| One short pulse every 5 seconds | Stopped, waiting for Go |
| Two short pulses every 5 seconds | Out of paper. Load more, then press Go. |
| Two long pulses every 5 seconds | A fault. Something needs checking before Go. |
| Three short pulses, once | Page finished |
| One short pulse, then one long | The answer to a button when nothing is wrong and there is nothing to do |

Pressing Info repeats the current pattern straight away. The status page needs working paper, so when paper is the problem, holding Info must give the paper or fault pattern instead.

**No pulse does not mean it is safe to reach in.** The pad is also still when the power is off or something has failed.

---

## Part 4: Build in stages

Do not start a stage until the one before it passes. Early mistakes are cheap here.

| Stage | Build | Move on when |
| --- | --- | --- |
| **1. One dot** | Pins 1.0 mm and 1.5 mm wide, one grooved scrap, a kitchen scale, and the real paper. No motors. | Braille readers have picked a pin without being told which is which, and you know the force for a good dot. Up to about 3 kg: carry on. More than that: stop, and have the press, arms, and beams worked out again. |
| **2. One wheel** | One wheel, one arm, the press, and the anvil, turned by hand | All eight patterns read cleanly at the left, middle, and right of the anvil |
| **3. Bench electronics** | Both boards, five loose motors, sensors, and buttons on a table, not in the machine | Part 5 and every firmware check in Part 6 pass |
| **4. Full machine** | Second arm, carriage, paper feed, controls, and every guard | A qualified person has checked it, and ten pages in a row still end on their perforations |

Have braille readers judge the dots at every stage. The working target is the Library of Congress book standard: 0.48 mm tall and 1.44 mm wide at the base. The 3D model still shows 1.5 mm pins. By calculation, a pin about 1.1 mm wide should come closer, because the paper adds width. Do not buy 24 pins until Stage 1 settles it.

Stage 3 can run at the same time as Stages 1 and 2, with different students. Finish it before any wiring goes into the machine.

---

## Part 5: Electrical checks before power

Do these with the supply unplugged and a multimeter that beeps. Take the fuses out when you finish.

1. Fit both fuses and turn the power switch on. Hold in both window switches and close both feed covers. Inlet + to the relay's input terminal should beep.
2. Press Stop. It should go quiet. Release Stop, then let go of each window switch and lift each feed cover, one at a time. Each one should make it go quiet.
3. With everything closed, inlet + to PWR IN + should stay quiet, because the relay is open.
4. With Stop pressed, inlet + to the converter's input should still beep.
5. Turn the power switch off. Both paths should go quiet.
6. The 5 V side should never beep to PWR IN + or to inlet +.
7. Minus should beep to every bare metal part of the frame.
8. No + point should beep to minus or to the frame. A short chirp as capacitors charge is normal. A steady beep is not.
9. No sensor wire or button signal wire should beep to 5 V, PWR IN +, or the relay wires.

**First power, with both boards unplugged from everything:**

Before you start, plug the supply into the wall on its own and measure it. It should read 23 to 25 V. Do not use it if it reads more.

1. Fit both fuses, press Stop, and plug in. The 1 A fuse comes after the 4 A fuse, so it cannot be tested alone.
2. Check for 5.0 to 5.1 V at the converter's output.
3. Release Stop. The wire to PWR IN + should stay at 0 V.
4. Press Go. That wire should read about 24 V and stay there.
5. Press Stop, then release it. The wire should drop to 0 V and stay there until Go is pressed again. Repeat with each window switch, each feed cover, and the power switch.

---

## Part 6: Firmware

The code in [`firmware-embosser/`](../firmware-embosser/) has two halves:

| Board | State |
| --- | --- |
| Spider (motors and sensors) | **Written, but never run on a real board.** It has printed correct pages on a simulated machine, and the finished program has run on a simulated chip. |
| ESP32-S3 (files, buttons, beeper) | **Written, but never run on a real board.** The finished program has run on a simulated chip and printed a file through the simulated machine, with Go and Stop. That simulated chip has no USB or Wi-Fi, so those two have only been compiled. The web page has been tried in a browser. |

### What the code does now

These rules have tests. Change one and a test should fail.

| Rule | Why |
| --- | --- |
| Press the **right** column first (wheel B). Press the **left** column (wheel A) 24 mm later, exactly four cells. | Wheel B sits on the right, and the carriage moves left to right, so wheel B reaches each cell first. An earlier version of this guide said to delay wheel B by 26.5 mm. That puts the two halves of a cell 50.5 mm apart. |
| One press per cell, with both wheels, then four more at the end of each line | Those four finish the left columns still waiting. |
| At most 33 cells on a line | 33 cells need 216 mm of the 225 mm carriage travel. Longer lines move their last word to the next line. A 40-cell file therefore prints, but its layout changes. Format files for 33 cells. |
| Advance exactly 279.4 mm per page, with at most 27 lines on it | The sheet is not a whole number of lines. Counting 27 lines alone drifts 9.4 mm on every page. |
| Find zero before the first move, and after every stop: press down first, then the wheels, then the carriage | The pins may still be through the paper when power comes back. |
| After a stop or a fault, eject that sheet and print the whole page again | A cell with only one column made reads as a different letter. |
| After running out of paper, do not eject | The new paper was loaded by hand at the top of a page. |
| Start the carriage and wheels only while the pins are clear | The pins are clear for about 40 % of each press turn. Moving sooner could tear the paper. |
| Turn the press slowly until the carriage has stopped and settled, then fast through the paper | This saves the most time on each line. |
| Check carriage zero and both wheels after every line, before the paper feeds | A missed step cannot carry into the next line. |
| Stop with a `motion` fault if a sensor disagrees or a move is late | The page is ejected and printed again. |
| Refuse Go while motor power is off, and do nothing when it returns | Only a new press of Go may start motion. |
| Turn everything off within 1 ms of losing motor power, and about a second after the link goes quiet | The relay is the main protection. This is the second one. |
| Set up all five motor drivers each time motor power returns, and check their answers | They lose their settings with the power. Until all five confirm, the motors cannot be switched on. |
| Wait 1.2 seconds before the first move after Go | So hands can move away. |
| Check the press sensor on every step of the carriage, wheels, and paper | If the pins are not clear, everything stops within three steps. |
| Stop if the press sensor changes at the wrong angle | The press motor has slipped. |
| Lower the holding current after 1 minute with nothing to print | So the motors do not sit and heat up. |
| Send the Spider one page at a time | The ESP32-S3 keeps that page until the Spider says it is done, so it can repeat it. |
| Count the cells and lines of each page on both boards | If a message is lost on the wires, the counts differ, and the page is printed again after Go. |
| Ignore a Go that was already down when the machine stopped, or when Stop was released | The relay does not cover someone already holding Go. They have to let go and press again. |
| After Go, ask the Spider for up to 2 seconds | The relay and the drivers need about half a second to be ready. |
| Beep and pulse for 1.1 seconds before every job, and after every Go | So hands can move away. |
| Never clear a fault over USB or Wi-Fi | Only a person at the machine may start it again. |
| Store the whole file before printing, one file at a time, and wipe it afterwards | A lost connection cannot leave half a document on paper. |
| Refuse Word, PDF, and other files that are not braille | They would print as nonsense. |

The timing is in [`emboss_cycle`](../firmware-embosser/emboss_cycle.h). On a simulated machine, 33 cells of sample text take 4.33 seconds and 33 full cells take 4.62 seconds. With the real step pulses added, a page averages 4.47 seconds a line. Those use design figures, not measurements.

### Still to do

- Measure the paper moved by one feed motor turn. The code uses 31.75 mm, from the 3D model.
- Try USB and Wi-Fi on a real board.

### Putting the firmware on the Spider

There are three versions. **Use them in this order.**

| Version | What it does |
| --- | --- |
| `bench` | Turns one loose motor at a time from typed commands. It does **not** check that the pins are clear, so never use it on the assembled machine. |
| `slow` | The embosser at half speed, about 9 seconds a line |
| `fast` | The embosser at its design speed |

1. On a Linux computer, install `gcc-arm-none-eabi` and `libnewlib-arm-none-eabi`. In `firmware-embosser/`, run `make spider EMBOSSER_VERSION=2`. Without that ending you get the program for version 3, which is wrong for this machine.
2. Copy `spider/build/v2/bench/firmware.bin` onto a micro SD card. Keep the name `firmware.bin`.
3. With the board off, put the card in the Spider, then power the board. FYSETC says to wait about 30 seconds while the light beside the card blinks.
4. Join a USB serial adapter to the Raspberry Pi plug, in place of the ESP32-S3. It must be a **3.3 V** one. Connect only TX, RX, and ground, crossed as above.
5. Open a serial terminal at 115200 baud, type `help`, and press Enter. The answers are plain lines of text, so a screen reader can read them.

This needs the bootloader the board is sold with. FYSETC moved its start address on June 23, 2021. An older board needs the newer bootloader first.

| Command | What it does |
| --- | --- |
| `sensors` | Reads all five sensors and the motor supply |
| `drivers` | Sets up the five drivers and names any that do not answer |
| `turn 3 3200` | Turns M3 one turn. `turn 3 -3200` turns it back. |
| `home 5` | Finds zero on M5. Also works for M3, M6, and M7. |
| Any key | Stops the motor |

If a motor turns the wrong way, set `.reverse = 1` for it in [`emboss_machine.c`](../firmware-embosser/emboss_machine.c). Check that each driver's two sense resistors are marked `R110`. If not, change `sense_mohm` there, or the motor current will be wrong.

### Putting the firmware on the ESP32-S3

Load both boards from the same copy of this project. The messages between them must match.

1. Install [PlatformIO](https://platformio.org/): `pip install platformio`. It works on Windows, Mac, and Linux.
2. Take the board out of the machine, or switch the machine off and unplug the Spider's link.
3. Plug the computer into the socket marked **UART**. In `firmware-embosser/esp32/`, run `pio run -e version2 -t upload`. Without `-e version2` you get the program for version 3, which is wrong for this machine.
4. Move the cable to the socket marked **USB**. That one is for printing.

If your board has only one USB socket, hold its BOOT button while you plug it in, then upload. Later on, send `BRFSET update` first instead.

### Sending it a file

Files are braille files that end in `.brf`, up to 2 MB, laid out for 33 cells and 27 lines.

| Way | How |
| --- | --- |
| **USB cable** | Send the file to the embosser's serial port. On Windows, find the COM number in Device Manager, then run `copy /b file.brf \\.\COM5` in Command Prompt. On a Mac or Linux, use the command below. The file ends after 1.5 seconds of quiet. Wait until it has printed before you send the next one. |
| **Web page** | Open `http://braillatron.local` on the same network. Choose the file, then Print. The page works with a keyboard and has labels for a screen reader. |
| **Port 9100** | For programs that print to a network address. The file ends when the connection closes. |

On Linux the port is usually `/dev/ttyACM0`. On a Mac it starts with `/dev/cu.usbmodem`. `raw -echo` stops the computer from changing the file.

```bash
(stty raw -echo; cat file.brf) < /dev/ttyACM0 > /dev/ttyACM0
```

If the machine is ready, it gives one long pulse and starts. If it is stopped, the file waits for Go.

**Use the USB cable for private student documents.** Files sent over Wi-Fi are not encrypted, and anyone on the same network can print. The embosser never sends a file back out, and it wipes each one after printing.

### Setting up Wi-Fi

Open the embosser's serial port in a serial terminal. The speed does not matter. Type a line and press Enter. The answers are plain text, and each starts with `BRFSAY`.

| Type this | What it does |
| --- | --- |
| `BRFSET` | Lists these commands |
| `BRFSET network NAME` | Saves the network name |
| `BRFSET password PASSWORD` | Saves its password, 8 to 63 characters |
| `BRFSET info` | Shows the state, the network, and the web address. Never the password. |
| `BRFSET forget` | Forgets the network and turns Wi-Fi off |
| `BRFSET update` | Gets a board with one USB socket ready for new firmware |

It joins ordinary 2.4 GHz networks with a name and a password. It cannot join a school network that asks each person to sign in. Ask the school's IT staff for a guest or device network, and do not use your own login. The password is kept on the board without encryption, so use `BRFSET forget` before the machine changes hands.

**Bench checks before the firmware may run the assembled machine**, all with loose motors:

- [ ] Each motor turns the right way and the right distance.
- [ ] Each sensor and button is read correctly, including when unplugged. The bench version's `sensors` command shows the sensors.
- [ ] Each driver is marked `R110`, and `drivers` finds all five.
- [ ] The carriage switch changes about 1 mm before the carriage's stop, with room to spare. The firmware parks the carriage 1 mm past that point at the end of every line.
- [ ] Stop kills all five motors in the middle of a move. Releasing it moves nothing for a full minute, until Go is pressed. The same is true of each window switch and each feed cover switch.
- [ ] Turning the power off and on moves nothing until Go is pressed.
- [ ] Holding Go while Stop is released, a window is closed, or the power is switched on moves nothing.
- [ ] Every start comes with a long pulse of at least 1 second before anything moves.
- [ ] Unplugging the link between the boards stops the motors.
- [ ] A one-page file finishes with the right number of cells and lines, over USB, over the web page, and through port 9100. A 100-page file over USB loses nothing.
- [ ] Stop in the middle of a page, then Go: that sheet comes out, and the whole page prints again.
- [ ] A braille reader finds no half-made cells and no shifted columns on a page of full cells.
- [ ] Each pulse pattern can be felt and told apart with the panel screwed down.
- [ ] Unplugging the press sensor stops the job before the carriage or wheels move again.
- [ ] The motor supply never passes 27 V while the carriage and press brake hard, or when Stop is pressed at full speed. Use an oscilloscope, because a multimeter is too slow to see it. If it does pass 27 V, slow the braking down, or ask the qualified person about a brake circuit.
- [ ] The supply current is measured with all motors running, and it is within the ratings of the fuse, supply, stop button, and switches.

**Stop checks on the assembled machine**, once a qualified person has cleared it for power. Loose motors cannot show these:

- [ ] With the motors on, press Stop and twist it free as fast as you can, 20 times. The motors stay dead every time until Go is pressed. If they come back even once, unplug it and check the Schottky diode.
- [ ] With an oscilloscope on PWR IN, press Stop while the carriage runs at each speed you use. It never passes 27 V. If it does, run slower.

**Speed and reliability checks on the assembled machine**, once a qualified person has cleared it for power:

- [ ] After a 6 mm step, the head stops shaking within 30 ms.
- [ ] 1,000 lines in a row print with no missed step.
- [ ] A full 33-cell line takes under 5 seconds, from its first move until the machine is ready for the next line.
- [ ] Braille readers find the dots as good at full speed as at slow speed.

If a check fails, slow the machine down first. A correct page matters more than a fast one.

---

## Part 7: Before anyone uses it

- [ ] A person qualified in electrical and machine safety has checked the finished machine **before it is first powered**, and again before a student uses it. The earlier safety reviews covered 15 V, so the 24 V wiring needs a full check.
- [ ] Every guard, window, and fixed cover is on and held by screws that need a tool. Only the two feed covers open by hand.
- [ ] Lifting either feed cover stops all five motors before a 6 mm drill shank fits under its inside edge. Closing it moves nothing until Go is pressed.
- [ ] Every cut metal edge is rounded. A cloth run along it does not snag.
- [ ] The carriage motor's mount has been checked for heat on a long run. Stop above 70 °C.
- [ ] The stop test above has been repeated on the assembled machine, in the middle of a page.
- [ ] The noise has been measured where the user sits, and the qualified person has judged it.
- [ ] A blind user has loaded paper, printed, stopped, and restarted it without sighted help.

**Every time it is switched on:** press Go, wait for it to be ready, then press Stop and release it. Nothing should move until Go is pressed again. If anything does, turn it off and do not use it.

**To load paper:** press Stop, then open only the two feed covers.

**Before opening anything that takes a tool, every time:** press Stop, turn the power switch off, and pull the plug out of the machine. Wait a minute, because motors can be hot. The switches on the windows and feed covers are a backup, not a way to turn it off.

---

## The paper path

The 3D model now has a finished paper path (December 24, 2026). It has been checked on a computer only. Nothing has been built, and no real paper has been through it. Distances are measured from the embossing bar, back toward the front of the machine.

![The feed table seen from above and in front. Two yellow covers sit over the orange feed wheels, one at each side. The right one is folded open and lies flat on the table, so its wheel's pins show. The left one is closed.](../mechanical/images/feed-covers.png)

| Problem | What the model has now |
| --- | --- |
| The paper sensor sat after the feed pins, so a sheet could leave the pins before the sensor saw its end. | The sensor is 68.6 mm before the bar, 20.6 mm ahead of the pins (48 mm before the bar). By calculation, one 10 mm line feed is still safe after the sensor sees the end. |
| Nothing held the paper up across the 27 mm between the two tables, except at the 66 mm wide shoe (the small moving plate that carries the paper under the bar). | Both tables reach in, which leaves a 16 mm gap. The shoe is narrower from front to back, with 1 mm to each table. The easel's edge slopes down 0.7 mm, so slightly curled paper should ride up over it. |
| The covers over the feed pins needed a tool. | Two hinged covers open by hand. Each has a ribbed tab at the front, folds flat on the table, and clicks when it is closed. |
| The paper could not be moved by hand. | **No knob.** See below. |

**Stiffeners.** The table edges now pass about 1 mm above the moving arms. By a computer strength estimate, a firm 50 N push (about 5 kg) would have bent the easel's edge 1.5 mm and the feed table's 0.8 mm. A length of aluminum angle (an L-shaped bar) under each one brings that down to about 0.6 mm and 0.4 mm. The estimate treats each angle and its table as one piece, so press on the real ones while someone pushes the carriage by hand.

**Why there is no knob.** Both ends of the feed shaft are closed in: one by the belt and the control panel, the other by the power box. A knob that connects only while it is pushed in would need a moving clutch through one of those boxes. Anywhere else, it would be a turning part near hands. With a cover open, the motors are meant to have no power, so the feed wheels can be turned with a finger instead. How easily they turn has not been tested. The Paper button also feeds a page.

### What a finger can reach

These were measured in the model with balls 5.6, 8.6, and 12 mm wide, standing in for fingertips.

| Feed covers | Feed pins and shaft | Moving carriage |
| --- | --- | --- |
| Old screwed-on covers | The smallest ball touched the pins through a slot | Not touched |
| Closed | Not touched. The nearest is 3.3 mm away, through the cover. | Not touched |
| Lifted 10 degrees | The smallest ball touched them. The other two did not. | Not touched |
| Open | **All three touched them** | Not touched |

So each cover has its own switch in the motor supply loop, and lifting a cover is meant to cut the power to all five motors. Set each switch so it lets go before a 6 mm drill shank fits under the cover's inside edge. That gap is worked out from the model. The real switch's travel is not known, so measure it.

What the switches do not cover:

- A pencil or a thin tool can press a switch through its small hole while the cover is open.
- An ordinary snap switch can stick closed. The qualified person must decide whether these need to be safety interlock switches, a kind whose contacts are forced apart when the cover opens.
- If someone is holding Go while the last cover closes, the relay pulls in straight away. It does the same when Stop is released.

### Loading paper by touch

1. Press **Stop**.
2. Slide a hand along the table's front edge, in from each side, until you find a ribbed tab. Lift each one up and out until its cover lies flat.
3. With a fingertip, turn the feed wheels until a pin on each stands straight up beside the raised line on the block next to it.
4. Count five holes down from the paper's top edge, on both sides. Put the fifth holes on those two pins. The top edge slides in under the guards.
5. Press the other holes onto their pins, and smooth the sheet flat.
6. Press each cover down until it clicks. If the paper stops it, start again.
7. Twist Stop to release it, then press **Go**.

By calculation, this puts the middle of the first line about 9 mm below the top edge. That assumes holes 1/2 in apart, with the first one 1/4 in from the fold. The 1/4 in was not confirmed, so measure your paper. If it differs, count to the hole that puts the edge about 9 mm past the bar.

**Leave a spare sheet on the stack.** The pins sit before the bar, so they cannot pull the last loose sheet all the way through. By calculation, about the last 6 of its 27 lines would be lost.

### Check on the real machine

- [ ] Ten sheets of the real paper, including curled ones, cross the bar without catching on the easel or the shoe.
- [ ] The sensor sees the end of the paper while the pins still hold it.
- [ ] Each cover switch lets go before a 6 mm shank fits under the cover.
- [ ] Nothing rubs when someone presses on either table and the carriage is pushed from end to end by hand.
- [ ] Blind users can find, open, load, and close the covers without help, and turn the feed wheels with a finger.

---

## Still undecided

- The real force for one dot, and the pin width (Stage 1)
- The cell spacing. This build uses 6.0 mm cells with 2.5 mm between dots. The Library of Congress book standard uses 6.2 mm and 2.34 mm. Changing it means new wheel holes, new groove spacing, and a new wheel gap, so have braille readers decide before those are made.
- Whether the cover and window switches need to be safety interlock switches, which the qualified person decides
- Exact stop button, relay, switches, inlet, converter, and motor part numbers
- Real supply current
- Whether the pulse pad can be felt clearly through the finished panel. Have deaf-blind users judge it on the bench, and choose the patterns with them.
- An easier way to give the machine its Wi-Fi details than typing them over USB
