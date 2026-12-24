# Low-metal version

**Status:** the chosen direction, not built yet (December 24, 2026). Only the one-dot test press is drawn. The project lead wants people without a machinist to be able to build the embosser. The [build guide](../specs/Embosser%20Skeleton%20Build%20Guide.md) and the [head design](Embossing%20Head%20Design%20Exploration.md) still describe the machined version.

The goal is to cut the custom metalwork, estimated at $500 to $1,200 a machine, without changing how the embosser works. The wheels, press, motors, electronics, firmware, and controls all stay the same.

## What a builder should need

| | Limit |
| --- | --- |
| Printer | An ordinary open printer with a 256 mm bed. The project lead's is a Bambu Lab A1. |
| Plastic | PETG, flame-rated PETG, and a little TPU. **No ASA or ABS.** Bambu [advises against printing them on the A1](https://wiki.bambulab.com/en/a1/manual/faq) except in a well-ventilated room, away from people. |
| Tools | Hacksaw, file, hand drill, screwdrivers, and a small vise |
| Ordered metal | Flat laser-cut shapes from an online shop. No milling, turning, or bending. |

## The answer

Yes, most of it can be printed. The model has **23 custom metal pieces**. This plan replaces 17 of them with printed parts or store-bought stock. The other six become flat laser-cut shapes with no milling, turning, or bending.

| | Machined version | Low-metal version |
| --- | --- | --- |
| Custom metal | $500 to $1,200 | **$40 to $80**, one flat laser-cut order |
| Extra rods, strips, and angle | | $60 to $110 |
| Extra filament | | $50 to $100 |
| Everything else | $521 to $846 | $521 to $846 |
| **Whole machine** | **About $1,020 to $2,050** | **About $670 to $1,140** |

These are rough estimates, not quotes.

## What happens to each piece

| Piece | Count | Its job | Replacement |
| --- | --- | --- | --- |
| Side plates | 2 | Hold the beams apart | Print, 12 mm thick |
| Carriage base, front, middle, and motor plates | 4 | Hold the wheels, press, and three motors | Print in PETG as one stiff box, with an air gap behind each motor |
| Press shaft, turned off center | 1 | Pushes the pins up | A plain 8 mm steel rod with a printed off-center sleeve inside 15 mm bearings |
| Wheel spindles | 2 | Back up the pins | 5 mm steel rod, cut to length, with flats filed by hand |
| Pivot pins | 2 | The arms rock on them | 8 mm steel dowel pins, held by printed caps |
| Grooved anvil | 1 | Shapes the dots | Four strips of 0.5 mm steel feeler stock on edge, with 2.0 mm printed spacers between them |
| Jack blocks | 2 | Set the anvil height | Print, with a steel nut inside |
| Floor panel | 1 | Closes the underside | Print in two halves |
| Table and easel stiffeners | 2 | Stop a hand bending the tables | Hardware-store aluminum angle, sawed and drilled at home |
| Feed table and reading easel | 2 | Carry the paper | Print, each with a **laser-cut steel strip** for its thin edge |
| Rocker arms | 4 | Carry the full pressing force | **Laser-cut steel**, 3 mm |

The aluminum beams, the rail, and the bearings are ordinary bought parts. They stay, and the beams still do most of the work of holding the anvil still.

## Why not print all of it

From [`analysis/low_metal.py`](analysis/low_metal.py). These are hand calculations with printed PETG taken at 1,500 MPa stiffness, a deliberately low guess.

**The arms.** They are the only structural parts where plastic costs dot quality.

| Version | Sag under a full cell | 1-dot cell | 6-dot cell |
| --- | --- | --- | --- |
| Machined | 0.13 mm | 0.52 mm | 0.43 mm |
| Everything printed, arms included | 0.22 mm | 0.55 mm | 0.41 mm |
| **Printed, with steel arms** | **0.14 mm** | **0.52 mm** | **0.43 mm** |

The last two columns are dot heights in the middle of the page, with the anvil set so a 3-dot cell is exactly 0.48 mm. With steel arms, the low-metal version comes out the same as the machined one. Printed arms are fine for early trials.

**The table edges.** The arms pass about 1 mm under them. By calculation, a firm 50 N push (about 5 kg) would bend a printed feed table edge 2 mm or more, down onto the moving arms. A 0.9 mm steel strip bends about 0.2 mm.

**Everything else** is barely loaded. The printed side plates stretch about 0.015 mm at worst.

## Bonuses

- **The anvil can follow the cell-spacing decision.** Rows of 2.5 mm or 2.34 mm need only a different printed spacer. The machined strip would have to be made again.
- **The one-dot test needs no milling or metal cutting.** Four ready-made feeler blades and printed spacers make the groove.
- **No turning job.** The off-center shaft was the hardest part to have made, and it spins off balance in the lathe.
- **A lighter carriage,** which should not hurt the line speed.

## What gets worse

- **Wear is unknown.** The target is 10 million presses. No usable figure was found for how printed PETG holds up that long. Glue a steel strip where each bearing rolls if an arm is printed, and treat the printed sleeve and carriage as parts to inspect and reprint.
- **Heat is the biggest open problem.** Aluminum plates carry heat away from the motors, and PETG does not. PETG also softens early: one flame-rated kind [lists a softening point of 70 °C](https://www.3djake.com/spectrum/pet-g-fr-v0-black), and motors can run that hot. The plan is metal spacers that leave an air gap, less motor current where there is strength to spare, and a long heat test before the design is final. The current model also has two ASA parts, the carriage motor's mount and the wide wire clip, and both need the same treatment.
- **Creep.** Plastic slowly gives way under a tight screw. Use wide washers or metal inserts, and check the screws again after the first week.
- **Safety has to be reviewed again.** The metal frame is part of the wiring safety: a loose + wire touching it is meant to blow a fuse. Plastic plates break that path, so every metal part left needs its own bond wire. The side plates also form a wall of the power box and control panel, so they need filament rated UL 94 V-0. Check for a real UL certificate: some makers say their "V0" filament is not certified. A qualified person must check this version before it has power.
- **Printer size.** The tables should each be a middle piece about 245 mm wide with two narrow side pieces. The seams then fall outside the 9.5 in (241 mm) paper, where a reader's fingers should not meet them. The A1's 256 mm bed should fit that.

## Order of work

1. **One-dot test, with the feeler-strip anvil.** The [test press](https://claude.ai/artifact/KTrvKYYG2onJtviNnaxSpR) is drawn, with build steps, but not built. The link is private, so ask the project lead for access. It stands on a kitchen scale, is printed in about 360 g of PETG, and needs no metal cutting. It settles the real force and pin width before anything big is printed.
2. **One wheel, one printed arm, and the printed press sleeve on a bench plate.** It shows whether the sleeve lasts.
3. **Laser-cut arms.** Compare them with the printed ones.
4. **Redraw the carriage, then the frame and tables,** using the measured force.
5. **New safety review, parts list, and build steps.** Then the build guide can switch to this version.

If a dot needs much more than 30 N, the arms, sleeve, and beams all have to be worked out again. That is why the one-dot test comes first.

## Parts to look up

| Part | What was found on December 24, 2026 |
| --- | --- |
| Feeler stock, 0.5 mm × 1/2 in × 12 in | [$3.95 each at Penn Tool](https://penntoolco.com/spi-thickness-gage-feeler-stock-0-5mm-thickness-91-406-9). Four needed. |
| Feeler blades for the test press, 0.020 in × 1/2 in × 5 in | [Precision Brand 19R20](https://www.tequipment.net/Precision-Brand/19R20/Feeler-Gage/), a pack of 10. A search showed about $29. Check the price before you order. |
| Laser-cut flat parts | [SendCutSend](https://sendcutsend.com/) has no minimum count. Other sites mention a $29 minimum order, which was not confirmed. Upload the shapes for a real quote. |
| Certified flame-rated PETG | [Prusament PETG V0](https://www.3djake.com/prusa/prusament-petg-v0-natural-nfc), about $58 for 1 kg. For the side plates, power box, and control panel. |
| Bearings, 15 × 24 × 5 mm (6802-2RS) | Common size. Four needed, in place of the 12 × 21 × 5 mm ones. |

## The archive

The machined design is kept in two places:

- **3D model:** a [separate copy](https://claude.ai/artifact/LibQTMkCJJmUXNQbffuMnk), private to the project lead. The [original model](https://claude.ai/artifact/XQTyAhsZALr7VTEjXjr1hB) is also unchanged so far.
- **Guides, math, and firmware:** this repository at commit `facba4b`.
