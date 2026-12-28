# Version 3 to-do list

Written December 28, 2026, to start the next round of work. Background is in the [version 3 proposal](Version%203%20Proposal.md). The math is in [`analysis/v3_head_check.py`](analysis/v3_head_check.py).

## Where things stand

- Version 2 is [archived](archive/printed-v2/README.md). Don't change it.
- The version 3 [head, die, press, paper feed, hood, electronics box, and control panel](https://claude.ai/artifact/PaBhQYcvukL5HCQJyPMCrX) are drawn: 187 pieces. Wires and sensors aren't drawn yet. The [one-cell test kit](https://claude.ai/artifact/JZVCMyrGiK6fYgfgTLeAKG) is drawn, with a print file. Both models are private to the project lead.
- The test kit has had its hazard check, and it now fits pins sold in the US. It is ready to print.
- Nothing has been printed, built, or tested.

## Decided

- Far fewer parts is the main goal. No custom metal. Printed on a Bambu Lab A1. Plug-in power.
- Keep both wheels. About 5 seconds a line is fast enough.
- Pages come out flat at the back. No sloped easel.
- Keep the hood, both hood switches, all four heat switches, and a cover on the feed motor. The electronics box is now that cover.
- **No buzzer for now** (December 28, 2026). Version 2's shaking pulse pad is left out, and nothing replaces it. Until it comes back, a deaf-blind user gets no signal from the machine itself.

## Still to decide

**The beeper.** "No buzzer" could also mean the small beeper that makes the sounds. It's still in the drawing: one piece, held by tape. Without it, the machine makes no sound when it's about to move, finishes a page, runs out of paper, or has a fault. It can be left out without changing anything else.

## The list, in order

1. **Test kit.**
   - [x] Check it for hazards. [What was found](Version%203%20Proposal.md#hazard-check-of-the-kit).
   - [x] Find rollers sold in the US and resize the kit. It now fits [1.5 × 19.8 mm rollers](Version%203%20Proposal.md#pins-you-can-buy-in-the-us), and 20 mm dowel pins too.
   - [ ] The project lead buys the pins, prints the kit, and presses dots.
2. **Use the results.** Change the machine's pins from 19.5 to 19.8 mm. That puts the two wheels 0.9 mm apart, so check that they can't touch. If the pin tips had to be rounded by hand, find a better way for 24 of them. Put the measured force, best wire, and best stop height into the proposal, the math, and the model. If a dot needs much more than 30 N, choose a stronger press motor.
3. **Electronics box.**
   - [x] Draw it, in flame-retardant plastic, with the motor board, Wi-Fi board, relay, fuse, and power inlet. [How it's laid out](Version%203%20Proposal.md#the-electronics-box).
   - [x] Test its strength on the computer.
   - [ ] [Measure the real parts](Version%203%20Proposal.md#measure-before-printing-the-box) before printing it.
   - [ ] Choose the motor board's version. Shops now mostly sell the Spider V3.0. The wiring rules were written for V2.3 and must be checked again.
4. **Draw the wiring path.** Give every cable a place to be tied down, including the feed motor's and the left hood switch's. Hood switches, heat switches, and the red stop button go in one chain that cuts motor power without the program. Print the channels into the base.
5. **Place the sensors:** head start position, both wheel start positions, press up, and paper edge. None are drawn.
6. **Control panel.**
   - [x] Draw Stop, Info, Paper, and Go, with braille and print labels. The panel is the top of the electronics box.
   - [ ] Print one label and read it by touch. The dots print on an upright wall, so they may come out rough.
7. **Cut more parts.** Aim for about 215 in all. The drawing has 187, which leaves about 28 for the wiring and sensors. Look at the 80 screws and nuts first. Don't remove safety parts to get there.
8. **Lower the risk of a jam.** The press motor could push over 1,000 N near the bottom of its stroke. Limit its current, and look for a way to sense a jam.
9. **Run a hazard check on the whole machine** once the electronics are drawn. Someone qualified must also check it.
10. **Update the firmware** for version 3's wheel spacing, head travel, and feed. The numbers are [in the proposal](Version%203%20Proposal.md#what-changes-in-the-firmware). Also: never turn a wheel while the die is down, and halve the feed motor's current when the paper is still.
11. **Write the parts list with real prices,** then the build steps. The $660 total is still a rough estimate.
12. **Before selling any,** have the college's technology transfer office look at patents.

## Prices still needed from the project lead

- The $35 filament: is it PETG or ABS, and is it rated UL 94 V-0?
- The $20 pair of rails: 2040 or 2020, and how long?
- The $27 bearings: does that cover every size?
