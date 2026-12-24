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
| C. One octagon wheel, two presses per cell | 2 | 0 | About 3 cells/s | **Build first**, as the bench rig |
| **D. Two octagon wheels, one press per cell** | **3** | **0** | **About 5 cells/s** | **Recommended** |
| E. Typewriter-style barrel with all 64 cells | 3 | 0 | Not calculated | 192 pins on a long, heavy barrel that must slide and turn |
| F. Coded wheel that lifts pins, then a dimpled roller presses them (OpenBraille style) | Not sized | 3 | Slow | Proven by a hobbyist, but selecting and pressing are separate passes |
| G. Sliding head with one NEMA 14 hammer per dot row, striking a 3D-printed dimpled roller (the EmBraille layout) | 3 | 3 | About 5 cells/s | Workable. Simplest to explain, and can place a dot anywhere for tactile graphics |

Speeds for C, D, and G are calculated from motor torque and contracted braille text. C and D use the slim carriage motor in the parts list, 10 ms for the carriage to settle, and the four extra stops D makes at the end of each line. G has not been redone that way, so its figure is too kind by comparison. An earlier version said 9 cells/s for D, which left those out. Expect the first build to be slower. D prints a 33-cell line in about 7 seconds and a 25-line page in about 3 minutes. C and D include a 0.9 mm gap that lets finished dots pass under the anvil. G does too.

C and D use the same wheel, arm, and motor, so C is the first half of D rather than throwaway work.

## How the recommended head works

One cell takes one turn of the press shaft:

1. **Bottom of the stroke.** The pins are clear of the paper for about 40% of the turn. The carriage steps 6 mm and both wheels turn to their next pattern.
2. **Rising.** The eccentric lifts both arms, and the pins push the paper into the anvil's grooves.
3. **Top.** All the dots are formed. The eccentric is near dead center here, which is why the motor needs only 8 N·cm to make 180 N.
4. **Falling.** Springs pull the arms down, and a printed shoe holds the paper back so it peels off the pins.

The wheels are 26.5 mm apart: four cells plus one 2.5 mm column. Wheel B is on the right and the carriage moves left to right, so wheel B reaches each cell first and makes its right column. Wheel A makes the left column four cells later, after 24 mm of travel. That is a whole number of cells, so one press does both wheels at every stop.

Details that make it work:

- **A face is a whole number of motor steps.** A 45° turn is exactly 25 full steps, so a face never lands between steps.
- **The motors stay still.** Each arm pivots on its motor's own axis, with a 1:1 belt to the wheel. The wheel stays square to the paper as the arm rocks.
- **The pins press on steel.** Each pin bottoms on the steel spindle, so the plastic wheel only locates it.
- **The faces are in a chosen order:** blank, 1, 2, 12, 3, 123, 13, 23. This gave the shortest average turn on a sample of contracted braille, but only about 5% shorter than counting order.
- **The anvil does not move.** It is a grooved aluminium strip on the upper beam.

## Beam stiffness

A full cell can press with 180 N. The beams in the model are 374 mm long. With the load in the middle:

| Support | Bend at mid-span, each |
| --- | --- |
| Two 8 mm rods | 2.44 mm |
| 12 × 12 mm steel bar | 0.57 mm |
| 2020 extrusion | 0.42 mm |
| **2040 extrusion on edge** | **0.06 mm** |

A dot is only 0.48 mm tall, so smooth rods would give faint dots in the middle of the page. Use 2040 extrusion on edge both above and below the paper. The two beams bend apart, so a full cell in the middle could still lose up to 0.12 mm, a quarter of its height. Stage 2 has to compare dots at the middle and the ends of the line. If the middle is faint, shim the middle of the anvil down or use a stiffer beam.

## Build order

| Stage | Build | Move on when |
| --- | --- | --- |
| 1. Dot force | Domed pins 1.0 mm and 1.5 mm wide, a scrap with a 2 mm groove, a bathroom scale, and the real cardstock | The force for a good dot is written down |
| 2. One wheel | One wheel, one arm, the press, and a short anvil on a bench plate | All eight patterns read cleanly, 100 times in a row |
| 3. Twin head | The second arm, carriage, rail, and belts | A full line reads correctly with even dot height |
| 4. Paper | Tractor feed and paper sensor | A 25-line page has no drift |

Do stage 1 first. It needs no motors and takes an afternoon. If a dot needs much more than 30 N, the press margin shrinks and the arms get thicker, and it is cheaper to learn that before printing anything.

Dot quality should be judged by braille readers, not only with calipers. The target is the Library of Congress book standard: 0.48 mm tall and 1.44 mm wide at the base. The paper adds to the pin's width, so by calculation a pin about 1.1 mm wide should come closer than the modelled 1.5 mm one.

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

The panel, the power switch, and the board wiring changed after that review, so they were reviewed again on December 24, 2026. The electrical changes are in the [build guide](../specs/Embosser%20Skeleton%20Build%20Guide.md). The 3D model now has these changes. The paper path was finished after this review and is covered in the third one below.

| Found | Change |
| --- | --- |
| The wire to Stop and the wire coming back shared a hole and ran near the moving carriage. If they touched, Stop and both window switches would be bypassed. | Separate holes 141 mm apart, a sleeve on each wire, and one covered crossing. By outline measurements over the full travel, the wires stay 12 mm from the carriage and 7 mm or more from its belt, and about 6 mm from the belt pulley. The metal frame is bonded to minus, so a loose + wire should blow a fuse. |
| Releasing Stop could let the motors start again, with only unwritten software to prevent it | A self-holding relay that is meant to keep the motors off until someone presses Go. It does not cover someone already holding Go. |
| The power box plastic had no flame rating, and small metal objects could fall through its top slots | Filament rated UL 94 V-0, a solid top and bottom, and downward vents in the outer side. No straight vertical line reaches a board. |
| Twisting Stop to release it could spin the whole button, and it had no braille label | A key that is meant to stop it turning, and STOP in braille and print |
| A deaf-blind user had no way to tell that the machine had stopped or was about to move | A pulse pad near Go that vibrates with the beeper |

### Third review, after the paper path

The paper path was changed and reviewed again on December 24, 2026, by the same AI assistant that made the changes, so it is not an independent check. The [build guide](../specs/Embosser%20Skeleton%20Build%20Guide.md#the-paper-path) has the measurements and the loading steps.

| Found | Change |
| --- | --- |
| With a feed cover open, a finger can touch the feed pins | A switch on each cover, in the same motor supply loop as Stop and the windows |
| A small finger could touch the pins through a slot in the old covers | The new covers have a closed groove |
| A firm hand on either table could bend its edge down onto the moving arms | An aluminum angle under each table, and a thinner edge on both |
| Thinning the easel's edge would have left it about 0.2 mm thick, like a blade | The edge stays 0.6 mm thick and is rounded by hand |
| A knob on the feed shaft would turn near hands | Left out |

Overlaps were looked for with the carriage, press, feed, and covers moved one at a time (14 places each), and with the carriage, press, and feed moved together (24 combinations). None were found. An exact check also passed for the covers, carriage, and feed on their own, on a version from just before the stiffeners were added. The exact check of the press with the carriage was too big for the tool to finish.

Still open:

- **Cover switches.** They are ordinary snap switches, which can stick, and a thin tool can press one through its hole.
- **Curled paper.** The new gap and the sloped edge have not been tried with real paper.
- **Table stiffness.** The estimates treat each angle and its table as one piece.
- **Stop button rating.** The listed contacts take about 4 to 5 A for motor loads, and the motors are estimated to draw 4 to 5 A. Measure the real current, or choose a higher-rated button, before relying on it.
- **Restart.** The relay is untested. The new firmware must also not start motion by itself when motor power comes back.
- **Relay.** No part has been confirmed for 15 V on its coil all the time. Many 12 V relays stop at about 13.2 V.
- **Hard hits on Stop.** The panel and its body were calculated for a push of 150 N (factors 5.9 and 5.3) and 500 N (1.8 and 1.6), for a typical print. A poor print could still break.
- **Window switches.** Someone can hold one in by hand with the window off. Press stop and unplug first.
- **Bought parts.** Button, switch, inlet, fuse holder, and controller sizes are typical figures. Measure the real parts before printing either box.
- **Press travel.** Clearance was sampled, not proven for the whole turn.
- **Metal fatigue** and the motor mount's temperature on a long run have not been checked.

The notetaker's hardware to-do list still describes a battery.

## Controls on the printer

The project lead chose these in December 2026. They replace the "no feed key and no cancel key" decision in the Two Product Draft. They are all in the model.

| Control | Press | Hold |
| --- | --- | --- |
| Stop (red, latching) | Breaks the motor supply directly | |
| Paper | Go to the top of the next page | |
| Go | Make the machine ready after it is switched on. After a stop, a jam, or running out of paper, print the interrupted page again from its top | Cancel the job |
| Info | Beep and pulse the status | Emboss a status page: version, connection, network name and address, paper and fault state, and a full-cell test line. Never the Wi-Fi password. |
| Power switch, beside the inlet | Turns off the motors and the electronics | |

A beeper and the pulse pad report status. Only Go may restart motion after Stop is released. The firmware for all of this is still to be written.

## Changes this needed in the software

These are made in [`embosser_head.h`](../shared/embosser_head.h) and [`firmware-embosser/`](../firmware-embosser/), and tested on a computer, not on motors:

1. The two groups are columns: dots 1, 2, 3 and dots 4, 5, 6.
2. The right column prints first and the left column 24 mm later. An earlier version of this list said to delay the second group by 26.5 mm, which scrambles every cell.
3. The six punch motors are replaced by two wheels and a press.
4. Lines stop at 33 cells, which needs 216 mm of travel. The carriage has about 225 mm.
5. A page is exactly 279.4 mm.

Still to do: at `max_accel: 500`, one 6 mm step takes 219 ms. The slim carriage motor in the parts list should manage about 60 ms. The [build guide](../specs/Embosser%20Skeleton%20Build%20Guide.md#part-6-firmware) lists the rest.

## Open questions

- **The notetaker's page length.** The embosser now feeds exactly 279.4 mm per page, with up to 27 lines. The notetaker still feeds 33 lines at 10 mm, which is 330 mm. That figure first appears in commit `0aa90a0` (June 29, 2026) with no source given. It may be a mix-up with cells: 33 cells is what fits across an 8.5 in sheet.
- **Cell spacing.** The machine uses 6.0 mm cells and 2.5 mm between dots. The Library of Congress book standard uses 6.2 mm and 2.34 mm. Braille readers should compare them before wheels and anvil are made.
- **Dot force.** 30 N per dot is assumed. No published measurement turned up. Stage 1 answers it.
- **Paper width.** The finished sheet is 8.5 × 11 in. Standard continuous computer paper of that size is 9.5 in wide with a 0.5 in strip on each side. Measure a sheet of the actual braille paper before cutting the frame.
- **Reading position.** Finished lines come out behind the upper beam, so a reader reaches over the machine. Reversing the feed would turn the page upside down. A slimmer beam or a steeper easel would shorten the reach.
- **Paper feed gearing.** The modelled sprocket drive moves 31.75 mm per motor turn. `printer.cfg` says 20.
- **Motor data.** Resistance, inductance, and torque values in the script are typical figures. Check them against the datasheets of the motors that get ordered.
