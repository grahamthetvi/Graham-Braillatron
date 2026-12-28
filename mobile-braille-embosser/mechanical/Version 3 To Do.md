# Version 3 to-do list

Written December 28, 2026, to start the next round of work. Background is in the [version 3 proposal](Version%203%20Proposal.md). The math is in [`analysis/v3_head_check.py`](analysis/v3_head_check.py).

## Where things stand

- Version 2 is [archived](archive/printed-v2/README.md). Don't change it.
- The version 3 [head, die, press, paper feed, and hood](https://claude.ai/artifact/PaBhQYcvukL5HCQJyPMCrX) are drawn: 165 pieces. The [one-cell test kit](https://claude.ai/artifact/JZVCMyrGiK6fYgfgTLeAKG) is drawn, with a print file. Both models are private to the project lead.
- Nothing has been printed, built, or tested.

## Decided

- Far fewer parts is the main goal. No custom metal. Printed on a Bambu Lab A1. Plug-in power.
- Keep both wheels. About 5 seconds a line is fast enough.
- Pages come out flat at the back. No sloped easel.
- Keep the hood, both hood switches, all four heat switches, and the feed motor cover.

## Still to decide

**The pulse pad.** It is a ribbed pad behind Go that shakes when the beeper sounds, so a deaf-blind user can tell that the machine is about to move, has finished a page, is out of paper, or has a fault. In version 2 it took 14 pieces. The choices:

1. Keep the signal with fewer pieces: one small motor fixed under the control panel, so the panel itself shakes. Suggested, but nobody has tested whether it can be felt.
2. Make the pad an add-on, with a socket and a space left ready for it.
3. Keep version 2's pad.

## The list, in order

1. **Test kit.** Check it for hazards. Find rollers that can be bought in the US (1.5 mm, rounded ends) and resize the kit if they are 15.8 mm long and not 19.5 mm. If they are, the wheel or its steel collar must change to match. The project lead then prints it and presses dots.
2. **Use the results.** Put the measured force, best wire, and best stop height into the proposal, the math, and the model. If a dot needs much more than 30 N, choose a stronger press motor.
3. **Draw the electronics box,** in flame-retardant plastic, with the motor board, Wi-Fi board, relay, fuse, and power inlet. Add strain relief for every cable, including the feed motor's and the left hood switch's.
4. **Draw the wiring path.** Hood switches, heat switches, and the red stop button go in one chain that cuts motor power without the program. Print the channels into the base.
5. **Place the sensors:** head start position, both wheel start positions, press up, and paper edge. None are drawn.
6. **Draw a plain control panel:** Stop, Info, Paper, and Go, with braille and print labels. Include whatever is decided about the pulse pad.
7. **Cut more parts.** Aim for about 50 pieces in steps 3 to 6, and about 215 in all. Look at the 74 screws and nuts first. Don't remove safety parts to get there.
8. **Lower the risk of a jam.** The press motor could push over 1,000 N near the bottom of its stroke. Limit its current, and look for a way to sense a jam.
9. **Run a hazard check on the whole machine** once the electronics are drawn. Someone qualified must also check it.
10. **Update the firmware** for version 3's wheel spacing, head travel, and feed. The numbers are [in the proposal](Version%203%20Proposal.md#what-changes-in-the-firmware). Also: never turn a wheel while the die is down, and halve the feed motor's current when the paper is still. **Written, and tested only on a simulated machine.** Motor currents, speeds, and sensor angles [still need bench results](../firmware-embosser/README.md#not-measured-for-version-3).
11. **Write the parts list with real prices,** then the build steps. The $660 total is still a rough estimate.
12. **Before selling any,** have the college's technology transfer office look at patents.

## Prices still needed from the project lead

- The $35 filament: is it PETG or ABS, and is it rated UL 94 V-0?
- The $20 pair of rails: 2040 or 2020, and how long?
- The $27 bearings: does that cover every size?
