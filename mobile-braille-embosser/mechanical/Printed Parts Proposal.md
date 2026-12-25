# Replacing the custom metal with printed and bought parts

**Status:** proposal, December 25, 2026. The 3D model has not been changed, and nothing has been built. The machined version is [archived](archive/machined-v1/README.md).

**Goal:** the same machine, buildable without a machinist, with as little custom metal as possible. The target printer is a Bambu Lab A1.

## Recommendation

There are 23 custom metal pieces.

- **Print 12 of them**, redrawn thicker. Copying the metal shapes in plastic would not work (see the numbers below).
- **Replace 4 with cut-to-length steel rod**: the two wheel spindles and the two pivot pins.
- **Make the press shaft from both**: a steel rod with a printed cam around it.
- **Order 6 online from the model's files**: the four rocker arms, the motor plate, and the anvil. No machinist, and no drilling at home.

The arms can be printed too, for trials (see [Printed arms](#printed-arms)). The motor plate and anvil are the two that should stay metal.

## Decided on December 25, 2026

- Order the six metal pieces online.
- The outside may grow about 8 mm in width, for the thicker side plates.
- Basic hand tools (hacksaw, file, drill) are available.
- The one-dot test is still to do. The design is being refined on paper first.

## Part by part

| Custom metal now | Count | Replace with | What to know |
| --- | --- | --- | --- |
| Side plates | 2 | **Print**, 12 mm thick in place of 8, with ribs | Each fits the A1's 256 mm bed flat. Bolts need steel washers and sleeves, because plastic slowly gives way under a tight screw. |
| Jack blocks | 2 | **Print** as part of the side plates, with a steel nut inside | This removes a joint that would tip in plastic. |
| Carriage base, front cheek, middle block | 3 | **Print** as one piece, with ribs. Front cheek 12 mm in place of 6 | Fewer screws, and stiffer than three plastic pieces bolted together. |
| Infeed table and reading easel | 2 | **Print** in two halves each, with a thin steel strip as the edge | The edges sit 0.9 to 1.0 mm above the moving arms. A plastic edge could bend 0.85 mm under a fingertip. A 1 mm stainless ruler cut to length bends about 0.02 mm. |
| Table and easel stiffeners | 2 | **Print** as ribs under the tables | Deep ribs do the angle's job, away from the arms. |
| Floor panel | 1 | **Print** in two halves | It carries almost no load. |
| Press shaft | 1 | **8 mm steel rod** with a **printed cam** around it | The rod carries the force. The four press bearings change to a common larger size (6802, 15 × 24 × 5 mm), and the shaft sits 1.5 mm lower. |
| Wheel spindles | 2 | **5 mm steel rod**, cut to length, with small flats filed by hand | A printed filing guide can set the flats. |
| Pivot pins | 2 | **8 mm steel rod**, cut to length, held by a printed cap | |
| Rocker arms | 4 | **Order laser-cut or CNC aluminum**, or print them | Printed arms need a deeper shape, and should be treated as wearing parts. The bearings can be glued in, so no reaming. Ask for **CNC-cut 4 mm** plate. SendCutSend's list of 6061 thicknesses goes from 3.2 to 4.75 mm, and 4.75 mm would make the arms hit each other or the wheel pulley. |
| Motor plate | 1 | **Order laser-cut aluminum** | It holds three motors that can run hot, and PETG softens at about 69 °C. It also grounds those motors. |
| Grooved anvil | 1 | **Order it CNC-cut** | The ridges between its grooves are only 0.5 mm wide, and they shape every dot. Printed plastic should wear quickly there. A resin print is fine for first dot tests. A Perkins brailler die can't replace it: the die covers one cell, and the anvil is a fixed strip across the whole line. |

The two clear windows are plastic already. They can be cut from a store-bought polycarbonate sheet.

**Filament.** Bambu does not recommend ABS, ASA, or polycarbonate on the A1 for large or strong parts, because it has no enclosure. That leaves PETG. The current model asks for ASA in one wire clip near the carriage motor, so that needs another answer too.

## What plastic does to the dots

A full cell presses with 180 N. Anything that bends takes height off the dot, and a dot is only 0.48 mm tall. This is the most a full cell could lose in the middle of the page before shimming:

| Version | Height lost | Share of a dot |
| --- | --- | --- |
| Machined metal (archived) | 0.13 mm | 26% |
| Same shapes, simply printed | 0.35 mm | 74% |
| Redrawn, with PETG arms | 0.21 mm | 44% |
| Redrawn, with PLA arms | 0.20 mm | 41% |
| **Redrawn, with metal arms** | **0.17 mm** | **35%** |

- Most of what remains, 0.12 mm, is the two bought beams. That is the same in every version.
- Raising or lowering the anvil can correct the average. It cannot correct the difference between a one-dot column and a full one, so that difference has to stay small.
- A printed arm of the same shape would be stressed to 12.6 MPa. The redrawn one is about 11 MPa, against 34 MPa for PETG HF and 39 MPa for PLA. That is plenty of margin for a single press, but it doesn't show that the arm would last 10 million presses.

The numbers come from [`printed_parts_check.py`](analysis/printed_parts_check.py). On the metal arm it gives a peak stress of 25 MPa, against 27 MPa in the 3D model's own test. It uses Bambu's data sheets for PETG HF and PLA Basic, and the project's assumed 30 N per dot. It leaves out heat, slow creep, knocks, and screws pulling out.

## Printed arms

Tested on a copy of the 3D model on December 25, 2026: PLA, 100% infill, 6 walls, lying flat, still 4 mm thick, and 12 mm deeper on the lower edge. The new edge curves around the press bearing.

| Check | Result |
| --- | --- |
| Strength, 45 N on each plate (3D model's print solver) | Safety factor 9.5 against a target of 3 |
| Drop at the wheel (2D check) | 0.03 mm, 6% of a dot. The old shape in PLA drops 0.06 mm |
| Clashes, moving one joint at a time | None found, with the present 21 mm press bearings. The 24 mm ones still need checking |

What this leaves out:

- **Heat.** PLA softens at 54 to 57 °C, and the wheel motors sit about 25 mm behind the arms, with their shafts a few millimetres away. PETG HF softens near 69 °C and drops 0.04 mm in the same shape, so it is the safer plastic if the motors run warm.
- **Wear and time.** Nothing here shows how many presses a printed arm lasts. A steel strip where the press bearing rolls would help.
- **Print quality, glued bearings, and the real force for a dot.**

## Two travelling Perkins dies

The idea: replace the fixed anvil with two Perkins dies that follow the wheels. It could work, but it is not recommended.

- The paper lies between the wheels and the dies, so the dies can't be fixed to the lower carriage. They need their own rail, carriage and belt above the paper, moving in step.
- The anvil's long grooves forgive sideways error. Round pockets don't: pins and pockets would have to meet within roughly 0.1 to 0.2 mm in both directions, on every cell.
- The dies would slide over finished dots, where the grooves let dots pass.
- A second rail and block like the first is 13 mm tall. The gap above the anvil's face is 6 mm. The machine would get taller.
- It removes one ordered part and adds a rail, two dies, a belt, and a second motor or a linked drive.

Perkins publishes no die dimensions on its listing. One die in hand would settle the pocket size and spacing.

## Grounding

Today the metal frame is one grounded piece, joined to the supply's minus at one point. A loose + wire that touches it is meant to blow a fuse. With plastic sides, each metal part becomes separate, so this has to be rebuilt:

1. **One ground point, many wires.** Fit a small terminal strip beside the power inlet. Run a separate wire from it to each beam, each cross bar, the rail, the feed shaft, the steel table edges, and the cases of the feed and carriage motors.
2. **One flexible wire to the carriage.** It goes to the metal motor plate, which grounds all three motors on it.
3. **Give the stop circuit its warning back.** A worn + wire would have touched grounded metal and blown the fuse. On plastic it could wear through unseen. Line the wire holes and lanes with copper foil tape joined to ground. Keep the separate holes and sleeves.
4. **Drain static.** Paper sliding over plastic builds up charge, which can reset or damage the boards. The grounded steel table edges touch the paper on both sides of the head and are meant to drain it.
5. **Test it.** The multimeter must beep from minus to every one of those metal parts, one at a time.

**Fire rating.** The side plates would become plastic next to the wiring. Flame-rated (UL 94 V-0) PETG is the cautious choice, but it is weaker and softens nearer 60 °C, so the side plates would need checking again with the real filament's data sheet.

The earlier safety reviews were of a metal machine. The new frame, the grounding, and a hard hit on the stop button (which hangs from the right side plate) all need checking again, and a qualified person still has to approve it before power.

## Cost

These are estimates, not quotes. Upload the files to an online shop for a real price.

| | Estimate |
| --- | --- |
| Extra PETG, 2 to 3 kg | $40 to $75 |
| Steel rod, bearings, steel strips, inserts, washers, ground wire, foil tape | $40 to $70 |
| Online-cut arms, motor plate, and anvil | $60 to $150 |
| **Total in place of $500 to $1,200** | **About $140 to $300** |

The rest of the machine is estimated at $520 to $850, so one machine would come to about $660 to $1,150.

## Order of work

1. **Do the one-dot test first.** If a dot needs much more than 30 N, every number here changes. The [Perkins brailler die](https://brailler.perkins.org/products/die-braille) (part 40-0062-0-0, $8.95 on December 25, 2026) is a ready-made metal block with six braille pockets, useful for comparing dots. Also test on a piece with this machine's grooves, because a groove may need a different force than a round pocket.
2. Redraw the head: carriage, cam, and arms. Print one wheel's worth and test it by hand (Stage 2).
3. Redraw the frame and tables, then the grounding and build steps.
4. Repeat the clash checks, stress tests, and safety review on the new model.

## Sources

- [Bambu Lab A1 FAQ](https://wiki.bambulab.com/en/a1/manual/faq) and [A1 specification](https://cdn.shopify.com/s/files/1/0635/8247/0318/files/A1_Spec_EN_1.pdf), for filaments
- [Bambu PLA Basic data sheet](https://cdn.shopify.com/s/files/1/0380/5149/files/Bambu_PLA_Basic_Technical_Data_Sheet.pdf)
- [PETG HF data sheet, copied by a reseller](https://botland.com.pl/img/art/inne/25540_karta_produktu.pdf)
- [Flame-rated PETG data sheet](https://cdn.shopify.com/s/files/1/1339/4265/files/TDS_PET-G-V0-FR_ROSA3D_EN.pdf)
- [Perkins "Die, Braille" listing](https://brailler.perkins.org/products/die-braille), found through the history of [punch-point](https://github.com/b-47/punch-point)
- [SendCutSend 6061 thicknesses](https://sendcutsend.com/materials/6061-aluminum)
- [SendCutSend](https://sendcutsend.com/materials/laser-cut-aluminum) (laser cutting) and [JLCCNC](https://jlccnc.com/) (CNC), as examples of online shops
