# Embossing head: design exploration

**Status:** proposal for the college build team. Nothing here has been built. Numbers come from [`analysis/head_analysis.py`](analysis/head_analysis.py); lines marked *assumed* need a bench test.

**3D model of concept D:** <https://claude.ai/artifact/XQTyAhsZALr7VTEjXjr1hB> (private to the project lead until shared). The part sizes in the model win over this note where they differ.

> **Decision (December 2026):** the project lead chose concept D, the twin octagon-wheel head, over concept G, the EmBraille's layout with NEMA motors in place of its solenoids.

## Pictures

These show the model on December 24, 2026, with the control panel, the pulse pad, and the changes from the second safety review. The paper path is being reworked, so later versions will look different. The animation frames are from before the control panel was added.

![Four views of the embosser. It is a low teal and grey machine with a flat paper table, a beam across the middle with an orange braille nameplate, and a white reading easel behind it. A control panel runs along the right side, with a large red stop button on a yellow plate at the front. A power box on the left has narrow vents in its outer side, and a power switch, USB socket, and power inlet on its back.](images/embosser-views.png)

![The control panel from above and at an angle. From front to back: the red stop button on a yellow plate, a round Info button with a raised letter i, a square Paper button, a triangular Go button, and a ribbed pulse pad. Stop, Info, Paper, and Go each have a raised label in braille and print.](images/button-panel.png)

![Eight frames from the model's demonstration. The top row shows paper on the machine, the wheel arms moving under the beam, and a finished group of braille dots. The bottom row shows one eight-sided wheel turning to a pattern, pressing up to raise a dot, and dropping away.](images/embossing-animation-frames.png)

## Recommendation

Build a **twin octagon-wheel head**.

- A column of braille has three dots, so it has only eight patterns, counting blank. An eight-sided wheel carries one pattern on each side, as fixed steel pins.
- A NEMA 14 turns the wheel left or right to bring up the pattern. It only selects. It never pushes.
- One NEMA 17 turns an eccentric shaft that presses both wheels up into the paper. It supplies all the force.
- One wheel makes the left column (dots 1, 2, 3) and the other makes the right column (dots 4, 5, 6).

There are 24 fixed pins and no sliding pins. The head needs three motors instead of six, and the whole machine needs five of the board's eight driver sockets.

The wheels sit under the paper and push up, so the dots rise on the top face. A reader can feel the line as soon as the carriage moves off it.

## What we know about the EmBraille

The [EmBraille manual](https://viewplus.com/downloads/docs/manuals/VPEmBrailleUserManual_2020Aug.pdf) shows a print head that slides left and right and says it carries two "hammering solenoids". A roller moves the paper. The manual does not say what the roller's surface looks like. The original Tiger patent, [US 5,823,691](https://patents.google.com/patent/US5823691A/en), describes the same layout with a patterned roller about 40 mm across that the punches strike against. Google Patents lists that patent as expired in 2017.

The manual lists up to 25 characters per second, single-sided, on paper up to 8.5 in wide, at 11 lb.

The closest published design to concepts C and D is by Electronic Brailler: [US 2012/0304875](https://patents.google.com/patent/US20120304875A1/en) and [WO 2009/065115](https://patents.google.com/patent/WO2009065115A1/en). It describes an octagonal wheel with one dot pattern per side and a grooved anvil. Google Patents lists the first as abandoned and the second as ceased. A parent application, US 2009/0129843, was not checked. ViewPlus holds an active 2025 patent, [US 12,491,708](https://patents.google.com/patent/US12491708B2/en), on a carriage with a separate actuator for each tool and a matching die carried on the other arm. Ask the college's technology-transfer office to review these before anyone sells a machine.

## Two problems in the current plan

**1. Six separate punches do not fit.** `print_contract.h` fires dots 1, 3, 5, then moves 2.5 mm and fires dots 2, 4, 6. In a braille cell, dot 4 is 2.5 mm to the right of dot 1. After that 2.5 mm move, the punch for dot 4 has to be exactly where the punch for dot 1 already is. Dots 3 and 6 collide the same way. Firing by column avoids this, because one set of three punch positions makes dots 1, 2, 3 and then dots 4, 5, 6. That is what the wheels do.

**2. The punches are too weak as configured.** At `rotation_distance: 40`, a NEMA 14 with 18 N·cm of torque makes at most 28 N, and about 14 N with a normal safety margin. The working assumption is 30 N per dot.

## Concepts compared

| Concept | Motors in head | Moving pins | Speed | Verdict |
| --- | --- | --- | --- | --- |
| A. Six direct punches (current spec) | 6 | 6 | Not calculated | Layout conflict, weak, heavy |
| B. Rolling wheel, steppers flick pin selectors left or right | 3 | 72 pins and 72 sliders on a 12-cell wheel | Likely fastest | Hard to print: about 1 mm of plastic between pins, and any one can jam |
| C. One octagon wheel, two presses per cell | 2 | 0 | About 5 cells/s | **Build first**, as the bench rig |
| **D. Two octagon wheels, one press per cell** | **3** | **0** | **About 9 cells/s** | **Recommended** |
| E. Typewriter-style barrel with all 64 cells | 3 | 0 | Not calculated | 192 pins on a long, heavy barrel that must slide and turn |
| F. Coded wheel that lifts pins, then a dimpled roller presses them (OpenBraille style) | Not sized | 3 | Slow | Proven by a hobbyist, but selecting and pressing are separate passes |
| G. Sliding head with one NEMA 14 hammer per dot row, striking a 3D-printed dimpled roller (the EmBraille layout) | 3 | 3 | About 5 cells/s | Workable. Simplest to explain, and can place a dot anywhere for tactile graphics |

Speeds for C, D, and G are calculated from motor torque and contracted braille text. Expect the first build to be slower. D prints a 33-cell line in about 4 seconds and a 25-line page in about 1.7 minutes. C and D include a 0.9 mm gap that lets finished dots pass under the anvil. G does too.

C and D use the same wheel, arm, and motor, so C is the first half of D rather than throwaway work.

## How the recommended head works

One cell takes one turn of the press shaft:

1. **Bottom of the stroke.** The pins are clear of the paper for about 40% of the turn. The carriage steps 6 mm and both wheels turn to their next pattern.
2. **Rising.** The eccentric lifts both arms, and the pins push the paper into the anvil's grooves.
3. **Top.** All the dots are formed. The eccentric is near dead center here, which is why the motor needs only 8 N·cm to make 180 N.
4. **Falling.** Springs pull the arms down, and a printed shoe holds the paper back so it peels off the pins.

The wheels are 26.5 mm apart: four cells plus one 2.5 mm column. Wheel B therefore finishes the cell that wheel A started four steps earlier. The software already has a delay queue for this kind of offset.

Details that make it work:

- **A face is a whole number of motor steps.** A 45° turn is exactly 25 full steps, so a face never lands between steps.
- **The motors stay still.** Each arm pivots on its motor's own axis, with a 1:1 belt to the wheel. The wheel stays square to the paper as the arm rocks.
- **The pins press on steel.** Each pin bottoms on the steel spindle, so the plastic wheel only locates it.
- **The faces are in a chosen order:** blank, 1, 2, 12, 3, 123, 13, 23. This gave the shortest average turn on a sample of contracted braille, but only about 5% shorter than counting order.
- **The anvil does not move.** It is a grooved aluminium strip on the upper beam.

## Beam stiffness

A full cell can press with 180 N. Over a 300 mm span:

| Support | Bend at mid-span |
| --- | --- |
| Two 8 mm rods | 1.26 mm |
| 12 × 12 mm steel bar | 0.29 mm |
| 2020 extrusion | 0.22 mm |
| **2040 extrusion on edge** | **0.03 mm** |

A dot is only 0.5 mm tall, so smooth rods would give faint dots in the middle of the page. Use 2040 extrusion on edge both above and below the paper.

## Build order

| Stage | Build | Move on when |
| --- | --- | --- |
| 1. Dot force | One 1.5 mm domed pin, a scrap with a 2 mm groove, a bathroom scale, and the real cardstock | The force for a good dot is written down |
| 2. One wheel | One wheel, one arm, the press, and a short anvil on a bench plate | All eight patterns read cleanly, 100 times in a row |
| 3. Twin head | The second arm, carriage, rail, and belts | A full line reads correctly with even dot height |
| 4. Paper | Tractor feed and paper sensor | A 25-line page has no drift |

Do stage 1 first. It needs no motors and takes an afternoon. If a dot needs much more than 30 N, the press margin shrinks and the arms get thicker, and it is cheaper to learn that before printing anything.

Dot quality should be judged by braille readers, not only with calipers. The target is the Library of Congress book standard: 0.48 mm tall and 1.44 mm wide at the base.

## Safety review of the concept D model

A design review in December 2026 looked for ways the machine could hurt someone or start a fire. It is not an engineer's approval, it can miss things, and nothing has been built. Someone qualified in electrical and machine safety should check the machine before it is powered, and again before a student uses it.

| Found | Changed in the model or build steps |
| --- | --- |
| Lithium pack with unfused wires near the cells, an unsettled charger, and no place to mount it | Certified 15 V, 5 to 6 A plug-in supply, no battery, 5 A motor fuse. The project lead confirmed the machine does not need to be portable. |
| No stop control drawn or listed, and windows that came off by hand | Latching stop button that breaks the motor supply directly, a switch on each window, and screws that need a tool |
| A 12 mm gap behind the reading easel, 13 mm slots under the windows, an open underside, and an open 21 mm motor hole | Easel closed down to the rear bar, vented floor panel added, hole removed. The widest opening found is now 3.2 mm, apart from the 3 mm paper slit. |
| Raw metal edge where a reader's hands and forearms rest | Edge rolled over a 9.5 mm radius, and a step to round every cut edge |
| Hardened pins driven in with a mallet | Pressed with a vise and soft jaws, wearing safety glasses |

### Second review, after the control panel

The panel, the power switch, and the board wiring changed after that review, so they were reviewed again on December 24, 2026. The electrical changes are in the [build guide](../specs/Embosser%20Skeleton%20Build%20Guide.md). The 3D model now has these changes. **It is not ready to print or wire from:** its paper path is being reworked, and that work has not been through a safety review.

| Found | Change |
| --- | --- |
| The wire to Stop and the wire coming back shared a hole and ran near the moving carriage. If they touched, Stop and both window switches would be bypassed. | Separate holes 141 mm apart, a sleeve on each wire, and one covered crossing. By outline measurements over the full travel, the wires stay 12 mm from the carriage and 7 mm or more from its belt, and about 6 mm from the belt pulley. The metal frame is bonded to minus, so a loose + wire should blow a fuse. |
| Releasing Stop could let the motors start again, with only unwritten software to prevent it | A self-holding relay that is meant to keep the motors off until someone presses Go. It does not cover someone already holding Go. |
| The power box plastic had no flame rating, and small metal objects could fall through its top slots | Filament rated UL 94 V-0, a solid top and bottom, and downward vents in the outer side. No straight vertical line reaches a board. |
| Twisting Stop to release it could spin the whole button, and it had no braille label | A key that is meant to stop it turning, and STOP in braille and print |
| A deaf-blind user had no way to tell that the machine had stopped or was about to move | A pulse pad near Go that vibrates with the beeper |

Still open:

- **Stop button rating.** The listed contacts take about 4 to 5 A for motor loads, and the motors are estimated to draw 4 to 5 A. Measure the real current, or choose a higher-rated button, before relying on it.
- **Restart.** The relay is untested. The new firmware must also not start motion by itself when motor power comes back.
- **Relay.** No part has been confirmed for 15 V on its coil all the time. Many 12 V relays stop at about 13.2 V.
- **Hard hits on Stop.** The panel and its body were calculated for a push of 150 N (factors 5.9 and 5.3) and 500 N (1.8 and 1.6), for a typical print. A poor print could still break.
- **Window switches.** Someone can hold one in by hand with the window off. Press stop and unplug first.
- **Bought parts.** Button, switch, inlet, fuse holder, and controller sizes are typical figures. Measure the real parts before printing either box.
- **Press travel.** Clearance was sampled at 13 press positions, not proven for the whole turn.
- **Metal fatigue** and the motor mount's temperature on a long run have not been checked.

The notetaker's hardware to-do list still describes a battery.

## Controls on the printer

The project lead chose these in December 2026. They replace the "no feed key and no cancel key" decision in the Two Product Draft. They are all in the model.

| Control | Press | Hold |
| --- | --- | --- |
| Stop (red, latching) | Breaks the motor supply directly | |
| Paper | Go to the top of the next page | |
| Go | Make the machine ready after it is switched on. Continue after a stop, a jam, or running out of paper | Cancel the job |
| Info | Beep the status | Emboss a status page: version, connection, network name and address, paper and fault state, and a full-cell test line. Never the Wi-Fi password. |
| Power switch, beside the inlet | Turns off the motors and the electronics | |

A beeper and the pulse pad report status. Only Go may restart motion after Stop is released. The firmware for all of this is still to be written.

## Changes this needs in the software

None of these have been made.

1. Change the two strike groups from 1, 3, 5 and 2, 4, 6 to columns 1, 2, 3 and 4, 5, 6.
2. Set the second group's delay to 26.5 mm for the twin head.
3. Replace the six `emboss_1`–`emboss_6` motors with `select_a`, `select_b`, and `press`.
4. Raise X acceleration. At `max_accel: 500`, one 6 mm step takes 219 ms. The motor should manage about 40 to 55 ms.
5. Extend X travel past the current 200 mm to about 225 mm, so both wheels reach every cell.

## Open questions

- **Page length.** The contract feeds 33 lines at 10 mm, which is 330 mm. The sheet is 11 in (279 mm), which holds 27. The figure first appears in commit `0aa90a0` (June 29, 2026) with no source given. It may be a mix-up with cells: 33 cells is what fits across an 8.5 in sheet. The page length should be corrected before paper feed is tested.
- **Dot force.** 30 N per dot is assumed. No published measurement turned up. Stage 1 answers it.
- **Paper width.** The finished sheet is 8.5 × 11 in. Standard continuous computer paper of that size is 9.5 in wide with a 0.5 in strip on each side. Measure a sheet of the actual braille paper before cutting the frame.
- **Reading position.** Finished lines come out behind the upper beam, so a reader reaches over the machine. Reversing the feed would turn the page upside down. A slimmer beam or a steeper easel would shorten the reach.
- **Paper feed gearing.** The modelled sprocket drive moves 31.75 mm per motor turn. `printer.cfg` says 20.
- **Motor data.** Resistance, inductance, and torque values in the script are typical figures. Check them against the datasheets of the motors that get ordered.
