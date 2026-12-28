# Version 3 to-do list

Written December 28, 2026, to start the next round of work. Background is in the [version 3 proposal](Version%203%20Proposal.md). The math is in [`analysis/v3_head_check.py`](analysis/v3_head_check.py).

## Where things stand

- Version 2 is [archived](archive/printed-v2/README.md). Don't change it.
- The version 3 [head, die, press, paper feed, hood, electronics box, and control panel](https://claude.ai/artifact/PaBhQYcvukL5HCQJyPMCrX) are drawn, with the wiring, the power cut-off chain, and the sensors: 205 pieces, plus the wires. The [one-cell test kit](https://claude.ai/artifact/JZVCMyrGiK6fYgfgTLeAKG) is drawn, with a print file. Both models are private to the project lead.
- The test kit has had its hazard check, and it now fits pins sold in the US. It is ready to print.
- Nothing has been printed, built, or tested.

## Decided

- Far fewer parts is the main goal. No custom metal. Printed on a Bambu Lab A1. Plug-in power.
- Keep both wheels. About 5 seconds a line is fast enough.
- Pages come out flat at the back. No sloped easel.
- Keep the hood, both hood switches, all four heat switches, and a cover on the feed motor. The electronics box is now that cover.
- **No buzzer for now** (December 28, 2026). Version 2's shaking pulse pad is left out, and nothing replaces it. Until it comes back, a deaf-blind user gets no signal from the machine itself.
- **Keep the small beeper** (December 28, 2026).
- **Motor board: FYSETC Spider V3.0,** the STM32F446 one, not the H7. [Why, and what is different about it](Version%203%20Proposal.md#the-motor-board).
- **Motors:** the project lead's three 40 mm NEMA 17s drive both wheels and the paper feed. Buy a 60 mm NEMA 17 for the press and a 40 mm one for the belt. The six small NEMA 14s aren't used. [Why](Version%203%20Proposal.md#the-motors).
- **Plastic:** PETG for the machine, and flame-rated (V-0) PETG for the electronics box and its lid. No PLA in the machine. [Why](Version%203%20Proposal.md#which-filament).

## The list, in order

1. **Test kit.**
   - [x] Check it for hazards. [What was found](Version%203%20Proposal.md#hazard-check-of-the-kit).
   - [x] Find rollers sold in the US and resize the kit. It now fits [1.5 × 19.8 mm rollers](Version%203%20Proposal.md#pins-you-can-buy-in-the-us), and 20 mm dowel pins too.
   - [ ] The project lead buys the pins, prints the kit, and presses dots.
2. **Use the results.** The machine is now drawn for the 19.8 mm pins. If the pin tips had to be rounded by hand, find a better way for 24 of them. Put the measured force, best wire, and best stop height into the proposal, the math, and the model. If a dot needs much more than 30 N, raise the press motor's current with care.
3. **Electronics box.**
   - [x] Draw it, in flame-retardant plastic, with the motor board, Wi-Fi board, relay, fuse, and power inlet. [How it's laid out](Version%203%20Proposal.md#the-electronics-box).
   - [x] Test its strength on the computer.
   - [ ] [Measure the real parts](Version%203%20Proposal.md#measure-before-printing-the-box) before printing it.
   - [x] Choose the motor board's version. It's the Spider V3.0, and the wiring rules were checked against it.
4. **Wiring.** The [wiring plan](Version%203%20Wiring%20Plan.md) has every wire.
   - [x] Draw the cables and the power cut-off chain, with grooves and tie points printed into the parts.
   - [x] Choose how every wire is joined. [The list, and the tools](Version%203%20Wiring%20Plan.md#how-each-wire-is-joined).
   - [x] Change the hood switches to ones with a 24 V DC rating. [Why](Version%203%20Wiring%20Plan.md#the-hood-switches).
   - [ ] Make and pull-test practice crimps before wiring anything.
   - [ ] Measure the motor current. The hood switches are rated for 5 A with a plain load, and the estimate is about 3 A at worst.
   - [ ] Have someone qualified check the plan before any power goes on.
5. **Sensors.** [What they are and where they sit](Version%203%20Proposal.md#the-sensors).
   - [x] Place them, with their wires: head start, both wheels' start, die up, and paper edge.
   - [x] Find the owned motors' size. They are 40 mm long with a 23 mm shaft. [The drawing](Version%203%20Proposal.md#the-owned-motors-drawing).
   - [ ] Test how hard an owned motor holds, before buying one for the press. [How](Version%203%20Proposal.md#the-motors).
   - [ ] Measure the slot sensor before printing the left side plate. The depth of its slot and the height of its light are guesses.
   - [ ] On the bench, check that the wheel sensor isn't upset by the motors' own magnetism.
   - [ ] On the machine, check that "die is up" goes away before the die touches the paper.
6. **Control panel.**
   - [x] Draw Stop, Info, Paper, and Go, with braille and print labels. The panel is the top of the electronics box.
   - [ ] Print one label and read it by touch. The dots print on an upright wall, so they may come out rough.
7. **Cut more parts.** Aim for about 215 in all. The machine is at 205, so the goal is met. Look at the 80 screws and nuts next. The three small parts that tell the program whether the motors have power might go too, if the motor drivers can report it. Don't remove safety parts to get there.
8. **Lower the risk of a jam.** *Set aside for now. The project lead wants to explore it later (December 28, 2026).* The press motor could push over 1,000 N near the bottom of its stroke. The second hazard check worked it out with the parts bending, and estimated about 370 N at the planned 1.05 A. Limit its current in the program, and look for a way to sense a jam. Also work out [how to free the die](Version%203%20Proposal.md#double-check-of-the-whole-machine) if it stops at the very bottom with the power off.
9. **Run a hazard check on the whole machine.** [What it found](Version%203%20Proposal.md#safety).
   - [x] Check the whole drawing with a fresh reviewer, and change what it found.
   - [ ] Not now, by the project lead's choice (December 28, 2026), but still open: whether the hood needs a [real interlock switch](Version%203%20Wiring%20Plan.md#a-choice-for-whoever-checks-this-a-real-interlock-switch).
   - [ ] Have someone qualified in electrical and machine safety check the design, and the finished machine before its first power.
10. **Update the firmware** for version 3's wheel spacing, head travel, and feed. The numbers are [in the proposal](Version%203%20Proposal.md#what-changes-in-the-firmware). Also: find both wheels' start with the one shared sensor, check each wheel's magnet again at the end of every line, one wheel at a time, because a wheel that slipped would print wrong letters and the sensor reads nothing while the wheels rest on blank, read "die is up" from the new sensor, never turn a wheel while the die is down, and halve the feed motor's current when the paper is still. The V3.0 motor board keeps the same chip pins, but its drivers' logic runs on 5 V, so check the pull-ups in `board.c`. From the hazard check: ask for the daily hood and Stop test and refuse to print until the motors' power has gone away both times, pull the "motors have power" pin down for a moment before each reading, and cap the press motor's current.
11. **Parts list and build steps.** A person will research the real parts and prices, by the project lead's choice (December 28, 2026). Then write the build steps. They must say to pause the wheels' print for the magnets, glue and tug-test all 24 pins, file a flat on each 8 mm rod under its screws, push the press cam firmly onto its motor, slide each wheel until its rows meet the die, and tighten the belt with the belt motor's slots. The $640 total is still a rough estimate.
12. **Before selling any,** have the college's technology transfer office look at patents.

## Prices still needed from the project lead

- The $35 filament: is it PETG or ABS? If it's rated UL 94 V-0, does its data sheet show the test and the thickness?
- The $20 pair of rails: 2040 or 2020, and how long?
- The $27 bearings: does that cover every size?
