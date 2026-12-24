# Embosser Skeleton Build Guide

**This is the project's default build:** the printer-only Braillatron embosser. It accepts a braille file (`.brf`) over USB or Wi-Fi and embosses it on tractor-fed paper. It has no braille keyboard, screen, or speech.

Building the full notetaker with keys and apps instead? Use the [Skeleton Prototype V5.1 Build Guide](Skeleton%20Prototype%20V5.1%20Build%20Guide.md). The parts lists are different, so do not mix them.

> **Status, December 2026:** designed, not built. No firmware exists for this head yet. Do not power the motors on the assembled machine until Part 6 says so. The 30 N per dot behind every motor and beam size is an assumption, so start with Stage 1.

## Where each answer lives

| Topic | Source |
| --- | --- |
| Why the machine looks like this, pictures, safety review | [Embossing Head Design Exploration](../mechanical/Embossing%20Head%20Design%20Exploration.md) |
| Every part, cut, screw, and assembly step | The **Build it** tab of the [3D model](https://claude.ai/artifact/XQTyAhsZALr7VTEjXjr1hB). It is private, so ask the project lead for access. |
| Motor, beam, and speed math | [`head_analysis.py`](../mechanical/analysis/head_analysis.py) |
| Wiring, boards, bring-up order, and firmware needs | **This guide** |
| The braille file, page size, and status messages | [`print_contract.md`](../shared/print_contract.md) |
| Messages between the two boards | [`embosser_link.h`](../shared/embosser_link.h) |

Where this guide and the 3D model disagree about a part or a dimension, the model wins. Tell the project lead so both can be corrected.

---

## Part 1: What it is made of

| Job | Part | Count |
| --- | --- | --- |
| Turn each wheel to a dot pattern | NEMA 14 stepper, 35 × 35 × 34 mm, 0.8 A | 2 |
| Press both wheels up into the paper | NEMA 17 stepper, 40 mm body, 1.5 A | 1 |
| Feed the paper | NEMA 17 stepper, 40 mm body, 1.5 A | 1 |
| Move the carriage | NEMA 17 stepper, 34 mm body | 1 |
| Drive the motors | FYSETC Spider V2.3 with 5 TMC2209 drivers | 1 |
| Receive files over USB and Wi-Fi | ESP32-S3 development board | 1 |
| Power everything | Certified, enclosed 15 V DC desktop supply, 5 to 6 A | 1 |
| Power the electronics | Insulated 15 V to 5 V step-down converter, 3 A | 1 |
| Zero the wheels and the press | TCST1103 slotted optical sensor | 3 |
| Zero the carriage | KW11 micro switch | 1 |
| See the edge of the paper | TCRT5000 reflective sensor | 1 |
| Cut motor power | 40 mm red latching stop button with two normally closed contacts | 1 |
| Cut motor power when a window is off | 10 A micro switch | 2 |
| Keep the motors off until someone presses Go | Two-pole relay and socket, contacts rated at least 10 A at 24 V DC, coil rated by its maker for continuous 15 V, with a diode across the coil | 1 |
| Turn the machine off | Latching rocker switch rated at least 10 A at 24 V **DC** | 1 |
| Protect the wiring | 5 A slow-blow fuse (all power), 1 A slow-blow fuse (electronics), both 32 V DC or more | 1 each |
| Local controls | Momentary buttons for Paper, Go, and Info, plus a small beeper. Go has two separate poles. | 3 + 1 |
| Let the user feel the status | Flat coin vibration motor, 10 × 3 mm, 3 V DC, with leads (BOJACK, already bought), under a soft-mounted pad | 2 |
| Connect a computer | Panel-mount USB socket, with its 5 V wire cut and insulated | 1 |
| Enclose the electronics | Filament rated UL 94 V-0 at the printed wall thickness, for the power box, its lid, and the control panel | |

There is **no battery**. The machine does not need to be portable.

Frame, printed parts, bearings, belts, and screws are on the shopping list in the 3D model's Build it tab.

**Check the relay's coil.** Many 12 V relays allow only about 13.2 V, and this supply is 15 V. The maker's data sheet must allow 15 V all the time.

**Check the printer's bed.** The control panel and its body are 232 mm long in the December 24 model.

**Do not print from the model yet.** Its paper path is being reworked. Ask the project lead which version to build.

**Measure the stop button's load.** Small stop buttons are often rated for only 4 to 5 A with motors, and these motors are estimated to draw about that much. Buy one with a higher DC rating, or measure the real current first.

---

## Part 2: Power wiring

```
[wall] ──► [15 V desktop supply]
                  │
             [DC inlet]
              +       −
              │       └──► common ground (Spider PWR IN −, converter −) and the metal frame
         [5 A fuse]
              │
       [power switch]
              │
              ├──► [stop button] ──► [front window switch] ──► [rear window switch] ──► [relay] ──► Spider PWR IN +
              │      both contacts in series                                                          (five motors)
              │
              └──► [1 A fuse] ──► [15 V to 5 V converter] ──► USB 5 V ──► ESP32-S3
                                                                    └──► Spider USB (logic only)
```

**What the relay does.** Its coil is fed only from the wire after the rear window switch. That feed goes through either the relay's own second contact or one pole of the Go button. When Stop, a window switch, or the power switch opens, the relay drops out and is meant to stay out. Closing the switch again should do nothing until someone presses Go. Its limit: if someone is holding Go down while Stop is released, the relay pulls in straight away.

So the motors have no power each time the machine is switched on. **Press Go once to make it ready.**

Rules that keep the stop button working:

1. **PWR IN + is reached only through the stop button, both window switches, and the relay.** No bypass wire or program may stand in for any of them, and the relay never replaces the stop button's own contacts.
2. **Leave BED IN empty.** It is for a heated bed.
3. **Leave the 24V / 48V / GND plug beside motor sockets M1 and M2 empty.** On the V2.3 diagram it is a separate supply for those two sockets. This build uses M3 to M7 instead.
4. **Set the Spider's 5 V jumper to USB5V, not DC5V.** Fit one position only. The board's logic then stays on when Stop is pressed, and no motor power is needed to keep it running.
5. **Set the converter to 5.0 to 5.1 V and check it with a multimeter before it touches either board.**
6. **Do not use the 5 V pins on the Spider's Pi header.** The ESP32-S3 already has its supply.

These rules were read from FYSETC's [V2.3 wiring and pinout diagrams](https://github.com/FYSETC/FYSETC-SPIDER). Other versions of the board differ. Check the diagram for the board in your hand before you connect anything. The same page lists 28 V as the highest input.

### Running the wires

- Use 18 AWG for the motor supply. Keep the button and sensor wires away from it.
- **Keep the wire going out to Stop apart from the wire coming back from the rear window switch.** Give each its own sleeve and its own hole. If those two rub through and touch, Stop and both window switches are bypassed, and nothing shows it.
- Tie every wire down, clear of the carriage, belts, and wheels over their full travel. Follow the route in the model.
- Connect the metal frame to minus at **one** point beside the inlet, on bare metal. A bare + wire that touches the frame should then blow a fuse. Bond any metal part that paint or plastic insulates from the frame.

---

## Part 3: Motors, sensors, and buttons

### Motor sockets

| Socket | Motor | Starting current |
| --- | --- | --- |
| M1, M2 | Empty | |
| M3 | Carriage | About 70 % of the motor's rating |
| M4 | Paper feed | About 70 % |
| M5 | Wheel A, dots 1, 2, 3 | About 70 % |
| M6 | Wheel B, dots 4, 5, 6 | About 70 % |
| M7 | Press | About 70 % |
| M8 | Empty | |

This assignment is new and untested. The socket numbers in [`emboss_steps.h`](../firmware-embosser/emboss_steps.h) describe the older six-punch head and have to be replaced. Never plug in or unplug a motor while it has power.

### Sensors, on the Spider's six limit-switch sockets

| Socket | Signal | Notes |
| --- | --- | --- |
| X_MIN | Wheel A zero | Slotted sensor |
| Y_MIN | Wheel B zero | Slotted sensor |
| Z_MIN | Press zero | Slotted sensor |
| X_MAX | Motor supply present | From PWR IN + through 39 kΩ, with 10 kΩ and 100 nF from the input to ground. That gives about 3.1 V at 15 V. Measure 3.3 V or less before connecting it. **Never connect 15 V to a board pin.** |
| Y_MAX | Paper edge | Reflective sensor |
| Z_MAX | Carriage zero | Micro switch. This socket has a voltage-converting circuit, and a jumper sets its supply pin. Use only its signal and ground pins. |

This assignment is proposed and untested. These inputs are shared with the drivers' DIAG pins, so leave the DIAG jumpers off.

### Buttons and beeper, on the ESP32-S3

| Signal | Notes |
| --- | --- |
| Paper, Info | Switch to ground |
| Go | The second pole of the Go switch, to ground. It must not touch the relay pole, which carries 15 V. |
| Beeper | Use a switched 5 V output, not a bare pin |
| Pulse pad | Two coin motors from 5 V, each through its own 27 Ω, ½ W resistor, switched together by a transistor with a diode across the motors. Never run them straight from a pin. The resistor assumes about 75 mA per motor, so measure 3.0 V or less across each one while it runs. |
| Link to the Spider | Three wires: TX, RX, ground. Frames are in `embosser_link.h`. |
| Computer | The rear USB socket, data wires only |

The ESP32-S3 pins and the Spider's serial port are **not chosen yet**. Write them here once they have been tried on the bench.

### What the controls do

| Control | Press | Hold |
| --- | --- | --- |
| **Stop** | Cuts motor power directly, with no software involved | |
| **Paper** | Go to the top of the next page | |
| **Go** | Make the machine ready after it is switched on. Continue after a stop, a jam, or running out of paper. | Cancel the job |
| **Info** | Beep the status | Emboss a status page: version, connection, network name and address, paper and fault state, and a line of full cells. Never the Wi-Fi password. |

Paper, Go, and Info are not safety stops. Only the red button is.

After Go is pressed, the machine must beep and wait at least 1 second before anything moves, so hands can move away.

### What the pulse pad says

The ribbed pad just behind Go shakes with the beeper, so a deaf-blind user can follow what the machine is doing. It is not a button.

| Pulse | Meaning |
| --- | --- |
| One long pulse, at least 1 second | About to move |
| One short pulse every 5 seconds | Stopped, waiting for Go |
| Two short pulses every 5 seconds | Out of paper, or a fault |
| Three short pulses, once | Page finished |

**No pulse does not mean it is safe to reach in.** The pad is also still when the power is off or something has failed.

---

## Part 4: Build in stages

Do not start a stage until the one before it passes. Early mistakes are cheap here.

| Stage | Build | Move on when |
| --- | --- | --- |
| **1. One dot** | One pin, one grooved scrap, a kitchen scale, and the real paper. No motors. | You know the force for a good dot. Up to about 3 kg: carry on. More than that: stop, and have the press, arms, and beams worked out again. |
| **2. One wheel** | One wheel, one arm, the press, and the anvil, turned by hand | All eight patterns read cleanly at the left, middle, and right of the anvil |
| **3. Bench electronics** | Both boards, five loose motors, sensors, and buttons on a table, not in the machine | Part 5 and every firmware check in Part 6 pass |
| **4. Full machine** | Second arm, carriage, paper feed, controls, and every guard | A qualified person has checked it, and a 25-line page has no drift |

Have braille readers judge the dots at every stage. The working target is 0.48 mm tall.

Stage 3 can run at the same time as Stages 1 and 2, with different students. Finish it before any wiring goes into the machine.

---

## Part 5: Electrical checks before power

Do these with the supply unplugged and a multimeter that beeps. Take the fuses out when you finish.

1. Fit both fuses and turn the power switch on. Hold in both window switches. Inlet + to the relay's input terminal should beep.
2. Press Stop. It should go quiet. Release Stop, then let go of each window switch in turn. Each one should make it go quiet.
3. With everything closed, inlet + to PWR IN + should stay quiet, because the relay is open.
4. With Stop pressed, inlet + to the converter's input should still beep.
5. Turn the power switch off. Both paths should go quiet.
6. The 5 V side should never beep to PWR IN + or to inlet +.
7. Minus should beep to every bare metal part of the frame.
8. No + point should beep to minus or to the frame. A short chirp as capacitors charge is normal. A steady beep is not.
9. No sensor wire or button signal wire should beep to 5 V, PWR IN +, or the relay wires.

**First power, with both boards unplugged from everything:**

1. Fit both fuses, press Stop, and plug in. The 1 A fuse comes after the 5 A fuse, so it cannot be tested alone.
2. Check for 5.0 to 5.1 V at the converter's output.
3. Release Stop. The wire to PWR IN + should stay at 0 V.
4. Press Go. That wire should read about 15 V and stay there.
5. Press Stop, then release it. The wire should drop to 0 V and stay there until Go is pressed again. Repeat with each window switch and with the power switch.

---

## Part 6: Firmware still to be written

The current code in [`firmware-embosser/`](../firmware-embosser/) handles files, status, and the link between boards, and its tests run on a normal computer. It still describes a head with six separate punches. **It must not run this machine.**

| Needed | Why |
| --- | --- |
| Punch by column: dots 1, 2, 3, then dots 4, 5, 6 | Replaces rows 1, 3, 5 and 2, 4, 6. Two of those older punch positions would need the same spot. |
| Delay wheel B by 26.5 mm of carriage travel | The wheels sit four cells plus one 2.5 mm column apart |
| Wheel, wheel, and press motors in place of six punches | Wheel sides in order: blank, 1, 2, 12, 3, 123, 13, 23. One side is 25 full motor steps. |
| Lower the press before anything else moves | The pins may be through the paper when power comes back |
| Move the carriage and turn the wheels only while the pins are clear | The pins are clear for about 40 % of each press turn |
| About 225 mm of carriage travel | So both wheels can reach every cell |
| 31.75 mm of paper per feed motor turn | From the 3D model. Measure it. |
| 27 lines per 11 in page at most | `BRAILLATRON_PAGE_LINES` is 33, which needs 330 mm. The sheet is 279 mm. |
| Notice when motor power goes away and returns | Then set up the motor drivers again and treat every position as lost until re-zeroed |
| Move only after someone presses Go | After Stop is released, after power returns, and after any fault. Ignore a Go that was pressed or held earlier. |
| Stop on a lost link | `embosser_link.h` already sets a 1000 ms limit |

**Bench checks before the firmware may run the assembled machine**, all with loose motors:

- [ ] Each motor turns the right way and the right distance.
- [ ] Each sensor and button is read correctly, including when unplugged.
- [ ] Stop kills all five motors in the middle of a move. Releasing it moves nothing for a full minute, until Go is pressed. The same is true of each window switch.
- [ ] Turning the power off and on moves nothing until Go is pressed.
- [ ] Unplugging the link between the boards stops the motors.
- [ ] A one-page file finishes with the right number of cells and lines.
- [ ] Each pulse pattern can be felt and told apart with the panel screwed down.
- [ ] The supply current is measured with all motors running, and it is within the ratings of the fuse, supply, stop button, and switches.

---

## Part 7: Before anyone uses it

- [ ] A person qualified in electrical and machine safety has checked the finished machine **before it is first powered**, and again before a student uses it.
- [ ] Every guard, window, and cover is on and held by screws that need a tool.
- [ ] Every cut metal edge is rounded. A cloth run along it does not snag.
- [ ] The carriage motor's mount has been checked for heat on a long run. Stop above 70 °C.
- [ ] The stop test above has been repeated on the assembled machine, in the middle of a page.
- [ ] The noise has been measured where the user sits, and the qualified person has judged it.
- [ ] A blind user has loaded paper, printed, stopped, and restarted it without sighted help.

**Every time it is switched on:** press Go, wait for it to be ready, then press Stop and release it. Nothing should move until Go is pressed again. If anything does, turn it off and do not use it.

**Before opening it, every time:** press Stop, turn the power switch off, and pull the plug out of the machine. Wait a minute, because motors can be hot. The window switches are a backup, not a way to turn it off.

---

## Still undecided

- The real force for one dot (Stage 1)
- The ESP32-S3 pin numbers, and which of the Spider's serial ports links to the ESP32-S3
- Exact stop button, relay, switches, inlet, converter, and motor part numbers
- Real supply current
- Whether the pulse pad can be felt clearly through the finished panel. Have deaf-blind users judge it on the bench, and choose the patterns with them.
- How a user gives the machine its Wi-Fi details. The current plan sends them over USB.
