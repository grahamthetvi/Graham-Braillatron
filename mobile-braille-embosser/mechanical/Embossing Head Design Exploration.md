# Embossing head: design exploration

**Status:** proposal for the college build team. Nothing here has been built. Numbers come from [`analysis/head_analysis.py`](analysis/head_analysis.py); lines marked *assumed* need a bench test.

**3D model of concept D:** <https://claude.ai/artifact/XQTyAhsZALr7VTEjXjr1hB> (private to the project lead until shared). The part sizes in the model win over this note where they differ.

> **Decision (December 2026):** the project lead chose concept D, the twin octagon-wheel head, over concept G, the EmBraille's layout with NEMA motors in place of its solenoids.

> **Next version:** the project lead wants people without a machinist to be able to build this. The [Low-Metal Version](Low-Metal%20Version.md) plan replaces most of the custom metal with printed parts and stock. It is not drawn yet, so this note still describes the machined version.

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

## Speed and reliability strategy

The goal is a full 33-cell line in under 5 seconds, every time. **Keep one twin-wheel head, and fix its timing.** All of these times are calculated. Nothing has been built.

| Change, added in order | Full 33-cell line |
| --- | --- |
| As first designed: 34 mm carriage motor, press turning at one steady speed, 15 V | 5.9 to 7.7 s |
| 40 mm carriage motor | 5.2 to 7.1 s |
| The press waits for the carriage, then turns fast (10 presses a second) | 4.6 to 5.4 s |
| **24 V supply, up to 12 presses a second** | **4.1 to 4.8 s** |

Each range covers 10 to 30 ms for the head to stop shaking after a move. **Settling has to stay under 30 ms**, so the build guide tests it. With a 1.6 kg head in place of 1.25 kg, the last row becomes 4.3 to 5.0 s.

**Why waiting helps most.** The pins are clear of the paper for only 40% of a turn. A press at one steady speed must run its whole turn slowly enough for the carriage to finish in that 40%. A press that waits is slow only while the pins are clear. This needs no new parts, and the timing code is in [`emboss_cycle`](../firmware-embosser/emboss_cycle.h).

### Would more wheels or rollers help?

| | One twin-wheel head | Two twin-wheel heads |
| --- | --- | --- |
| Full line | 4.1 to 4.8 s | 3.3 to 3.8 s |
| Motors | 5 | 8, which fills every socket on the board |
| Moving weight | About 1.25 kg | About 2.5 kg |
| Peak force on the beams | 180 N | 360 N |
| Dot height that could be lost mid-page | Up to 26% | Up to 43% |
| Machine width | As modelled | About 7 cm more |

- **A second head** saves about 1 second a line, but it doubles the parts that can fail and makes dots in the middle of the page fainter. Keep it for a later version.
- **More paper rollers** gain almost nothing. Feeding the paper takes about 0.1 second a line.

### Rules for reliability

1. **Emboss left to right only.** Every dot is then approached from the same side, so belt slack does not shift the columns.
2. **Check zero on every line.** The carriage switch and both wheels are checked after each return, before the paper feeds. A missed step cannot carry into the next line.
3. **Prove the pins are clear.** A wide notch in the press disc lets light through only while the pins are clear. The carriage and wheels may not start without it. An unplugged sensor must read "not clear".
4. **Stop on any mismatch.** The firmware reports a `motion` fault, ejects the sheet, and prints that page again.
5. **Plan for wear.** A page of full lines takes about 1,000 presses. The arm was checked for a million presses, which is only about 1,000 pages. Aim for 10 million, and recheck the arms, bearings, and pins for that.

### If the real machine is slower than 5 seconds

Try these in order: emboss in both directions (saves about 0.3 s, but belt slack then matters), a longer press stroke so the pins are clear for more of the turn, then a second head.

**Dot force can change the answer.** At 24 V, the press can turn this fast and keep a 2x torque margin:

| Force for one dot | Quickest press |
| --- | --- |
| 30 N (assumed) | 20.0 a second |
| 40 N | 17.0 a second |
| 50 N | 13.8 a second |
| 60 N | 11.2 a second, which is short of 12 |

Above about 60 N, no speed is slow enough, and the press has to be resized.

### Changes made in the 3D model

The model was changed to match on December 24, 2026. It has been checked on a computer only.

- **Carriage motor:** 40 mm long in place of 34 mm. The longer motor ran into the wire clip behind it, so that clip is now a wider one with both screws at the back. Two holes in the floor panel moved with it.
- **Press disc:** a notch 132° wide, centered on the sensor when the pins are at their lowest. The pins are clear for about 142° of the turn. The 10° difference allows for gluing the disc a little off.
- **The old notch would not have worked.** The sensor's light beam crosses the disc 9.7 mm from the shaft, by the [sensor's data sheet](https://www.vishay.com/docs/83764/tcst1103.pdf). The old notch stopped 11 mm from the shaft, so the light never got through. The new one reaches in to 7.5 mm. Measure the sensor you buy.
- **24 V:** the supply, relay, converter, and sensor resistor are changed in the parts list and build steps.

## What we know about the EmBraille

The [EmBraille manual](https://viewplus.com/downloads/docs/manuals/VPEmBrailleUserManual_2020Aug.pdf) shows a print head that slides left and right and says it carries two "hammering solenoids". A roller moves the paper. The manual does not say what the roller's surface looks like. The original Tiger patent, [US 5,823,691](https://patents.google.com/patent/US5823691A/en), describes the same layout with a patterned roller about 40 mm across that the punches strike against. Google Patents lists that patent as expired in 2017.

The manual lists up to 25 characters per second, single-sided, on paper up to 8.5 in wide, at 11 lb.

The closest published design to concepts C and D is by Electronic Brailler: [US 2012/0304875](https://patents.google.com/patent/US20120304875A1/en) and [WO 2009/065115](https://patents.google.com/patent/WO2009065115A1/en). It describes an octagonal wheel with one dot pattern per side and a grooved anvil. Google Patents lists the first as abandoned and the second as ceased. A parent application, US 2009/0129843, was not checked. ViewPlus holds an active 2025 patent, [US 12,491,708](https://patents.google.com/patent/US12491708B2/en), on a carriage with a separate actuator for each tool and a matching die carried on the other arm. Ask the college's technology-transfer office to review these before anyone sells a machine.

## Two problems in the current plan

**1. Six separate punches do not fit.** `print_contract.h` fires dots 1, 3, 5, then moves 2.5 mm and fires dots 2, 4, 6. In a braille cell, dot 4 is 2.5 mm to the right of dot 1. After that 2.5 mm move, the punch for dot 4 has to be exactly where the punch for dot 1 already is. Dots 3 and 6 collide the same way. Firing by column avoids this, because one set of three punch positions makes dots 1, 2, 3 and then dots 4, 5, 6. That is what the wheels do.

**2. The punches are too weak as configured.** At `rotation_distance: 40`, a NEMA 14 with 18 N·cm of torque makes at most 28 N, and about 14 N with a normal safety margin. The working assumption is 30 N per dot.

## Concepts compared

| Concept | Motors in head | Moving pins | Full 33-cell line | Verdict |
| --- | --- | --- | --- | --- |
| A. Six direct punches (current spec) | 6 | 6 | Not calculated | Layout conflict, weak, heavy |
| B. Rolling wheel, steppers flick pin selectors left or right | 3 | 72 pins and 72 sliders on a 12-cell wheel | Likely fastest | Hard to print: about 1 mm of plastic between pins, and any one can jam |
| C. One octagon wheel, two presses per cell | 2 | 0 | About 7.1 s | **Build first**, as the bench rig |
| **D. Two octagon wheels, one press per cell** | **3** | **0** | **About 4.5 s** | **Recommended** |
| E. Typewriter-style barrel with all 64 cells | 3 | 0 | Not calculated | 192 pins on a long, heavy barrel that must slide and turn |
| F. Coded wheel that lifts pins, then a dimpled roller presses them (OpenBraille style) | Not sized | 3 | Slow | Proven by a hobbyist, but selecting and pressing are separate passes |
| G. Sliding head with one NEMA 14 hammer per dot row, striking a 3D-printed dimpled roller (the EmBraille layout) | 3 | 3 | About 6.6 s | Workable. Simplest to explain, and can place a dot anywhere for tactile graphics |

Times for C, D, and G are calculated from motor torque and sample braille text. All three use a 24 V supply, a 40 mm carriage motor, a press or hammer that waits for the carriage, and 20 ms to settle. D includes the four extra stops at the end of each line. G assumes a 1.0 kg head. Expect the first build to be slower. At 4.5 seconds a line, D prints a full 25-line page in about 2 minutes. C and D include a 0.9 mm gap that lets finished dots pass under the anvil. G does too.

C and D use the same wheel, arm, and motor, so C is the first half of D rather than throwaway work.

## How the recommended head works

One cell takes one turn of the press shaft:

1. **Bottom of the stroke.** The pins are clear of the paper for about 40% of the turn. The carriage steps 6 mm and both wheels turn to their next pattern. The press slows down here until they have stopped and settled.
2. **Rising.** The press speeds up. The eccentric lifts both arms, and the pins push the paper into the anvil's grooves.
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
| Lithium pack with unfused wires near the cells, an unsettled charger, and no place to mount it | Certified 15 V, 5 to 6 A plug-in supply, no battery, 5 A motor fuse. The supply has since changed to 24 V, which this review did not cover. The project lead confirmed the machine does not need to be portable. |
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

### Fourth review, after the change to 24 V

The 24 V design was reviewed on December 24, 2026, by the same AI assistant that made the changes, so it is not an independent check. The figures are calculated, and nothing has been built. The [build guide](../specs/Embosser%20Skeleton%20Build%20Guide.md#part-2-power-wiring) has the wiring.

| Found | Change |
| --- | --- |
| Charge left in the motor board could flow back and hold the relay in for up to about 3 seconds after Stop. Releasing Stop in that time could power the motors without Go. The 15 V design had this fault too. The planned tests had the board unplugged, so they would have missed it. | A Schottky diode after the relay, and a quick stop-and-release test on the finished machine |
| Pressing Stop at full carriage speed could push the board past its 28 V limit. The test used loose motors, which cannot show it. | A surge diode at the board, and a repeat test on the finished machine |
| The supply gave more power than the machine needs, and could cut out before its 5 A fuse blew | A 3.75 A supply and a 4 A fuse. The steps now say what a supply that keeps restarting means. |
| The build steps told the firmware to find zero when motor power came back, without waiting for Go | Nothing may move until Go is newly pressed |
| The new wire clip held a Stop wire about 7 mm from the hotter carriage motor | The clip moved back, so the wire is about 10 mm away. It is printed in ASA, which softens later than PETG. |

Still open:

- **Cover switches.** They are ordinary snap switches, which can stick, and a thin tool can press one through its hole.
- **Curled paper.** The new gap and the sloped edge have not been tried with real paper.
- **Table stiffness.** The estimates treat each angle and its table as one piece.
- **Stop button rating.** The listed contacts take about 4 to 5 A for motor loads. At 24 V the whole machine is estimated to peak at about 3.4 A. Measure the real current before relying on it.
- **Restart.** The relay and its new diode are untested. The new firmware must also not start motion by itself when motor power comes back.
- **24 V wiring.** The supply changed from 15 V to 24 V after these reviews. A qualified person has to check the wiring again.
- **Relay.** The part is not chosen yet. Relays with 24 V coils are common, which was not true for 15 V.
- **Braking.** The surge diode limits a voltage spike but may still let it pass 28 V for a moment. Measure it on the finished machine.
- **Hard hits on Stop.** The panel and its body were calculated for a push of 150 N (factors 5.9 and 5.3) and 500 N (1.8 and 1.6), for a typical print. A poor print could still break.
- **Window switches.** Someone can hold one in by hand with the window off. Press stop and unplug first.
- **Bought parts.** Button, switch, inlet, fuse holder, and controller sizes are typical figures. Measure the real parts before printing either box.
- **Press travel.** Clearance was sampled, not proven for the whole turn.
- **Metal fatigue** (see the 10-million-press target above) and the motor mount's temperature on a long run have not been checked.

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

A beeper and the pulse pad report status. Only Go may restart motion after Stop is released. This is written for both boards and tested on simulated ones, not on a real machine.

## Changes this needed in the software

These are made in [`embosser_head.h`](../shared/embosser_head.h) and [`firmware-embosser/`](../firmware-embosser/), and tested on a computer, not on motors:

1. The two groups are columns: dots 1, 2, 3 and dots 4, 5, 6.
2. The right column prints first and the left column 24 mm later. An earlier version of this list said to delay the second group by 26.5 mm, which scrambles every cell.
3. The six punch motors are replaced by two wheels and a press.
4. Lines stop at 33 cells, which needs 216 mm of travel. The carriage has about 225 mm.
5. A page is exactly 279.4 mm.

Still to do: at `max_accel: 500`, one 6 mm step takes 219 ms. The 40 mm carriage motor should manage about 37 ms, plus settling. The [build guide](../specs/Embosser%20Skeleton%20Build%20Guide.md#part-6-firmware) lists the rest.

## Open questions

- **The notetaker's page length.** The embosser now feeds exactly 279.4 mm per page, with up to 27 lines. The notetaker still feeds 33 lines at 10 mm, which is 330 mm. That figure first appears in commit `0aa90a0` (June 29, 2026) with no source given. It may be a mix-up with cells: 33 cells is what fits across an 8.5 in sheet.
- **Cell spacing.** The machine uses 6.0 mm cells and 2.5 mm between dots. The Library of Congress book standard uses 6.2 mm and 2.34 mm. Braille readers should compare them before wheels and anvil are made.
- **Dot force.** 30 N per dot is assumed. No published measurement turned up. Stage 1 answers it.
- **Paper width.** The finished sheet is 8.5 × 11 in. Standard continuous computer paper of that size is 9.5 in wide with a 0.5 in strip on each side. Measure a sheet of the actual braille paper before cutting the frame.
- **Reading position.** Finished lines come out behind the upper beam, so a reader reaches over the machine. Reversing the feed would turn the page upside down. A slimmer beam or a steeper easel would shorten the reach.
- **Paper feed gearing.** The modelled sprocket drive moves 31.75 mm per motor turn. `printer.cfg` says 20.
- **Motor data.** Resistance, inductance, and torque values in the script are typical figures. Check them against the datasheets of the motors that get ordered.
