# Replacing the custom metal with printed and bought parts

**Status:** December 25, 2026. The whole machine has been redrawn for printing in a [private copy of the 3D model](https://claude.ai/artifact/Eipirz6H4o728h1W76qs2x): the moving head, the frame, the tables, and the grounding. Two guarded fans have been added. Nothing has been built. The machined version is [archived](archive/machined-v1/README.md).

**Goal:** the same machine, buildable without a machinist, with as little custom metal as possible. The target printer is a Bambu Lab A1.

## Recommendation

There are 23 custom metal pieces.

- **Print 12 of them**, redrawn thicker. Copying the metal shapes in plastic would not work (see the numbers below).
- **Replace 4 with cut-to-length steel rod**: the two wheel spindles and the two pivot pins.
- **Make the press shaft from both**: a steel rod with a printed cam around it.
- **Print the four rocker arms too**, in solid PETG (see [Printed arms](#printed-arms)). They are in the model now. If the dot tests show too much give, the same four plates can be ordered in metal.
- **Order 2 online from the model's files**: the motor plate and the anvil. These should stay metal.

## Decided on December 25, 2026

- Print the arms in PETG, and redraw the carriage around them. This replaces the earlier decision to order six metal pieces. Two are left to order: the motor plate and the anvil.
- The outside was allowed to grow about 8 mm in width, for thicker side plates. The redrawn plates didn't need it.
- Add a guarded fan mount and an air path past the motors. The motor plate stays metal.
- Basic hand tools (hacksaw, file, drill) are available.
- The one-dot test is still to do. The design is being refined on paper first.

## Part by part

| Custom metal now | Count | Replace with | What to know |
| --- | --- | --- | --- |
| Side plates | 2 | **Print** in solid flame-rated PETG, 8 mm thick as before | Drawn. The outside hasn't moved. Each fits the A1's bed flat. A printed block with two legs braces each plate where the press load enters. Wide steel washers spread the load of the main screws, because plastic slowly gives way under a tight screw. |
| Jack blocks | 2 | **Print** as part of the side plates, with a steel nut inside | Drawn. This removes a joint that would tip in plastic. |
| Carriage base, front cheek, middle block | 3 | **Print** as two pieces: a carriage body with ribs and a pivot post for each arm, and a bolted middle bearing block | Drawn. The block is separate so the press cam can be put in. |
| Infeed table and reading easel | 2 | **Print** in two halves each | Drawn. No steel edge strip is needed. The edges still sit 0.9 to 1.0 mm above the moving arms, but the finger guards cover the thin part. Behind it, a steel rod in the table and a steel angle in the easel carry a leaning hand. |
| Table and easel stiffeners | 2 | **Print** as ribs under the tables | Drawn. The table has ribs under it, and the easel is a hollow box. |
| Floor panel | 1 | **Print** in two halves, 3.5 mm thick | Drawn. It carries almost no load. |
| Press shaft | 1 | **8 mm steel rod** with a **printed cam** around it | Drawn, with a 6 mm rod. The four press bearings stay the same (6801, 12 × 21 × 5 mm) and the shaft stays at its old height. Only the front shaft bearing changes, to a 696 (6 × 15 × 5 mm). |
| Wheel spindles | 2 | **5 mm steel rod**, cut to length, with small flats filed by hand | A printed filing guide can set the flats. |
| Pivot pins | 2 | **8 mm steel rod**, cut to length, held by a printed cap | Drawn. Each pin now runs through the front wall and a post between its arm's two plates. |
| Rocker arms | 4 | **Print** in solid PETG, or order CNC-cut aluminum | Drawn as printed. Treat them as wearing parts. If you order metal instead, ask for **CNC-cut 4 mm** plate. SendCutSend's list of 6061 thicknesses goes from 3.2 to 4.75 mm, and 4.75 mm would make the arms hit each other or the wheel pulley. |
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

This was the first trial, on a copy of the 3D model on December 25, 2026. The redrawn head uses PETG arms with a taller tip (see [The redrawn head](#the-redrawn-head)). The trial arm was PLA, 100% infill, 6 walls, lying flat, still 4 mm thick, and 12 mm deeper on the lower edge. The new edge curves around the press bearing.

| Check | Result |
| --- | --- |
| Strength, 45 N on each plate (3D model's print solver) | Safety factor 9.5 against a target of 3 |
| Drop at the wheel (2D check) | 0.03 mm, 6% of a dot. The old shape in PLA drops 0.06 mm |
| Clashes, moving one joint at a time | None found, with the present 21 mm press bearings, which the redrawn head keeps |

What this leaves out:

- **Heat.** PLA softens at 54 to 57 °C, and the wheel motors sit about 25 mm behind the arms, with their shafts a few millimetres away. PETG HF softens near 69 °C and drops 0.04 mm in the same shape, so it is the safer plastic if the motors run warm.
- **Wear and time.** Nothing here shows how many presses a printed arm lasts. A steel strip where the press bearing rolls would help.
- **Print quality, glued bearings, and the real force for a dot.**

## The redrawn head

This is what the [new copy of the model](https://claude.ai/artifact/Eipirz6H4o728h1W76qs2x) has now. It keeps the twin wheels, the overlapping arms, the travel, and the rest of the machine as they were. The frame and tables came next (see [The redrawn frame and tables](#the-redrawn-frame-and-tables)).

![The redrawn moving head. Four gold printed arms and two orange printed wheels sit in a one-piece orange carriage body. A dark metal plate at the back holds the three motors.](images/printed-head.png)

Each strength result below is an **estimated pass for one part under one brief press**, from the 3D model's print solver. It is not proof that the part holds.

| Printed part (PETG) | Load tested | Safety factor | Movement |
| --- | --- | --- | --- |
| Rocker arm plate, solid | 45 N on each plate | 8.2 (target 3) | 0.084 mm (limit 0.10) |
| Carriage body, 60% infill | The arms and press cam at full press | 6.0 (target 4) | 0.081 mm (limit 0.10) |
| Press cam, over a steel rod | Full press, with 0.32 N·m of twist | 4.9 (target 4) | not limited |

- No overlaps were found with the head at rest, pressed, or at either end of its travel. Each joint was also moved by itself, at 13 positions. The exact check for touching parts could not finish.
- The carriage body needs no print supports, by the model's own check.
- **Main risk:** with a full cell, the printed head may give roughly 0.1 mm more than the metal one. A dot is about 0.48 mm, so dots in full cells could come out shallower than single dots. A test with one wheel decides this.
- **Not tested:** heat, slow creep, wear on the arms where the press bearings roll, and millions of presses.

A safety check of this version found no likely cause of serious injury or fire, but it can miss things. These changes came from it:

- **Heat is the open question.** Three motors clamp to the metal plate, and the plate clamps to PETG. A rough estimate puts the plate at 70 to 90 °C in a long job, and PETG starts to sag at about 65 to 70 °C. The build steps now measure these parts on the first long run and stop at 60 °C, with lower motor currents as the first answer. Nothing has been measured yet.
- The motor plate's ground wire now uses a longer M4 × 14 screw on bare metal, because an M4 × 10 barely reached the lock nut.
- The moving cables had nothing to hold them. The motor plate and the left side plate now have cable-tie holes.
- The press rod gets glue notches and a 5 kg pull test, since only glue holds it.

A qualified person still has to check the design before anyone uses it.

Two faults turned up in the **machined** model while redrawing it. The new version avoids both, but the archived one still has them:

1. The four sensor-rack screws cross the motor-plate screws inside the carriage base.
2. The carriage's M3 × 8 screws would hit the bottom of the rail block's 3.5 mm deep threads before they grip.

## The redrawn frame and tables

The [private copy of the model](https://claude.ai/artifact/Eipirz6H4o728h1W76qs2x) now has a printed frame around the printed head. The outside size, the paper path, and the controls are the same, apart from two fan boxes on the back. **Only two custom metal pieces are left: the motor plate and the anvil.**

![Two views of the whole machine. The first, from the front and one side, shows dark green printed side plates around a pale table and sloped easel, with the red stop button on the right. The second, from the back, shows two square fan guards side by side on the clear rear window.](images/printed-frame.png)

What changed:

- **Side plates.** Printed solid. Each has a block with two legs that reach past the upper beam, so the press load goes into the plate without tipping it. A bought steel disc sits under each height screw.
- **Table and easel.** Each is two halves that join in the middle. A steel rod runs through the table's ribs. The easel is a hollow box with a steel angle glued inside.
- **Finger guards.** Slightly shorter, 170 mm each, because the new side blocks close off their ends.
- **Floor.** Two halves joined by a printed strip, with air slots.
- **Fans.** Two bought 60 mm fans on the rear window blow room air at the carriage's motors. Air leaves through slots in the window and the floor. Each fan has a printed guard with 3.2 mm slots. They run from the 5 V supply, so they keep turning after Stop is pressed.
- **Heat switch.** A bought switch on the motor plate, meant to cut the motors at about 60 °C.

Each result is an **estimated pass for one part**, from the 3D model's print solver:

| Load tested | Safety factor | Movement |
| --- | --- | --- |
| Side plate, pressing a full cell, screws tight | 21.8 (target 4) | 0.045 mm (limit 0.05) |
| Side plate, pressing with its top screws slipped | 8.8 (target 4) | 0.32 mm, not limited |
| Side plate, machine lifted | 4.0 (target 3) | 0.26 mm (limit 1) |
| Table, a hand by the finger guard | 4.1 (target 3) | 0.57 mm (limit 0.6) |
| Table, a hard 25 kg lean near the middle | 3.3 (target 3) | 0.39 mm (limit 0.9) |
| Easel, a hand leaning on it | 7.1 (target 3) | 0.52 mm (limit 0.6) |
| Easel, a hard 25 kg lean near the middle | 5.0 (target 3) | 0.54 mm (limit 0.8) |
| Fan guard, pushed | 3.2 (target 3) | 0.41 mm (limit 2) |

- For a hand leaning near a sprocket, a separate, rougher calculation that includes the steel rod gave about 0.6 mm of drop at the table's edge, against a gap of 1.0 mm. The table results above leave the rod out.
- The eight older tests were solved again on the finished shape, and each is still an estimated pass.
- A quick check of the finished shape found no overlaps. The closest moving parts pass 1.0 mm under the table and 0.9 mm from the easel.
- **Some results are close to their limits:** the table's movement, the fan guard's strength, and the side plates' movement under the press.
- **Keep the main side-plate screws tight.** If the top ones slip, the beam can move about 0.3 mm, and dots would come out much shallower. Plastic relaxes, so check them again after the first weeks.
- **Not tested:** heat, slow creep, drops, and the bench-measured strength of real prints.

### What the safety review found, and what was changed

A review of the redrawn machine found three real faults. The design was changed to remove each one, but a second review has not been done.

| Fault found | Change meant to remove it |
| --- | --- |
| **Leaning hard.** Under a 25 kg lean, the printed table and easel could bend onto the moving arms or crack. | A 5 mm steel rod now runs under the whole table, and a 20 mm steel angle is glued inside the easel. Both are ordinary stock, cut once with a hacksaw. |
| **A fan stops unnoticed.** The metal motor plate could then get hot enough to soften the plastic round it. | A small bought heat switch on the motor plate cuts the motors at about 60 °C. They stay off until the plate cools and Go is pressed. Rubber bumpers keep a wall from blocking the fans. The easel is now flame-rated PETG. |
| **Loose wires.** The new ground and fan wires had no fixed path, so the moving head could catch and break one. | The ground bar moved into the closed power box. Every new wire has a fixed route, and the build steps include a pull test. |

Never leave out the rod, the angle, or the heat switch. The parts still go together without them, so nothing would look wrong.

These checks can miss things. The figures are estimates, and someone qualified should check the design before it's used.

## Two travelling Perkins dies

The idea: replace the fixed anvil with two Perkins dies that follow the wheels. It could work, but it is not recommended.

- The paper lies between the wheels and the dies, so the dies can't be fixed to the lower carriage. They need their own rail, carriage and belt above the paper, moving in step.
- The anvil's long grooves forgive sideways error. Round pockets don't: pins and pockets would have to meet within roughly 0.1 to 0.2 mm in both directions, on every cell.
- The dies would slide over finished dots, where the grooves let dots pass.
- A second rail and block like the first is 13 mm tall. The gap above the anvil's face is 6 mm. The machine would get taller.
- It removes one ordered part and adds a rail, two dies, a belt, and a second motor or a linked drive.

Perkins publishes no die dimensions on its listing. One die in hand would settle the pocket size and spacing.

## Grounding

The metal frame was one grounded piece, joined to the supply's minus at one point. With plastic sides, each metal part is separate. The new model and its build steps now do this:

1. **One ground point, many wires.** A small brass bar in the closed power box joins to the inlet's minus. Separate wires run from it to both beams, both cross bars, and the cases of the carriage and feed motors.
2. **One flexible wire to the carriage.** It goes to the metal motor plate, which grounds the three motors on it, the press motor included.
3. **Drain static.** Paper sliding over plastic builds up charge, which can reset or damage the boards. A strip of copper foil tape across the table carries it to ground. Short strips do the same for the feed shaft's bearings.
4. **Test it.** The multimeter must beep from minus to every metal part, one at a time.

One thing is weaker than in the metal machine. There, a worn + wire would touch grounded metal and blow the fuse. On plastic, it could wear through unseen. The separate holes, lanes, and sleeves are kept for this reason.

**Fire rating.** The side plates, floor, easel, and fan guards are drawn in flame-rated (UL 94 V-0) PETG, because they are next to the wiring or the warm motors. It is weaker than plain PETG and softens nearer 60 °C. The strength estimates use a typical value for it, so check the data sheet of the filament you buy.

The earlier safety reviews were of a metal machine. A qualified person still has to approve the printed one before it gets power.

## Cost

These are estimates, not quotes. Upload the files to an online shop for a real price.

| | Estimate |
| --- | --- |
| PETG, about 3 kg for the whole machine, more than 1 kg of it flame-rated | $40 to $75, or more if the flame-rated kind costs extra |
| Bearings, inserts, washers, ground wire, foil tape, brass bar, steel rod and angle, heat switch, two fans | $65 to $110 |
| Online-cut motor plate and anvil | Not priced again. All six pieces were $60 to $150 |
| **Total in place of $500 to $1,200** | **At most about $165 to $335** |

The rest of the machine is estimated at $520 to $850, so one machine would come to at most about $685 to $1,185.

## Order of work

1. **Do the one-dot test first.** If a dot needs much more than 30 N, every number here changes. The [Perkins brailler die](https://brailler.perkins.org/products/die-braille) (part 40-0062-0-0, $8.95 on December 25, 2026) is a ready-made metal block with six braille pockets, useful for comparing dots. Also test on a piece with this machine's grooves, because a groove may need a different force than a round pocket.
2. The head is redrawn. Print one wheel's worth and test it by hand (Stage 2). Compare one dot against a full column.
3. Measure the motors with a thermometer at full load, with and without the fans, before trusting any printed part near them.
4. Print the side plates and one table half, and check the fit. The frame, tables, grounding, fans, and build steps are redrawn.
5. Have a qualified person check the machine before it gets power.

## Sources

- [Bambu Lab A1 FAQ](https://wiki.bambulab.com/en/a1/manual/faq) and [A1 specification](https://cdn.shopify.com/s/files/1/0635/8247/0318/files/A1_Spec_EN_1.pdf), for filaments
- [Bambu PLA Basic data sheet](https://cdn.shopify.com/s/files/1/0380/5149/files/Bambu_PLA_Basic_Technical_Data_Sheet.pdf)
- [PETG HF data sheet, copied by a reseller](https://botland.com.pl/img/art/inne/25540_karta_produktu.pdf)
- [Flame-rated PETG data sheet](https://cdn.shopify.com/s/files/1/1339/4265/files/TDS_PET-G-V0-FR_ROSA3D_EN.pdf)
- [Perkins "Die, Braille" listing](https://brailler.perkins.org/products/die-braille), found through the history of [punch-point](https://github.com/b-47/punch-point)
- [SendCutSend 6061 thicknesses](https://sendcutsend.com/materials/6061-aluminum)
- [SendCutSend](https://sendcutsend.com/materials/laser-cut-aluminum) (laser cutting) and [JLCCNC](https://jlccnc.com/) (CNC), as examples of online shops
