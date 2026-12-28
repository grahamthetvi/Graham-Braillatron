# Version 3: fewer parts, and a die that comes down to the wheels

**Status:** proposal, December 27, 2026. Nothing has been built or tested. The figures come from [`analysis/v3_head_check.py`](analysis/v3_head_check.py), and lines marked *assumed* need a bench test. Version 2 is [archived](archive/printed-v2/README.md).

**See it:** the [3D model of the version 3 head, die, and press](https://claude.ai/artifact/PaBhQYcvukL5HCQJyPMCrX) and the [one-cell test kit](https://claude.ai/artifact/JZVCMyrGiK6fYgfgTLeAKG). Both are private to the project lead until shared.

**Goals, in order:** far fewer parts, no custom metal, a lower price, and a head and die we fully understand. Keep the two pin wheels.

## The idea

A braille dot needs two tools. The **head** has the pins that push the paper up. The **die** is what the paper is pushed into, so that a neat dot forms and the paper between dots stays flat.

In version 2 the die was a fixed metal bar and the wheels were lifted into it. Everything needed to lift them rode on the moving carriage: a motor, a cam, four arms, two belts, and 14 bearings.

**In version 3 the wheels stay put and the die moves.** One long die bar sits above the paper. One motor, bolted to the frame, pulls the whole bar down about 3 mm and lets it up again. That single change removes the arms, the wheel belts, the return springs, and the press motor from the carriage.

**The die lands on the head.** The die presses the paper onto a sprung plate around the pins, and that plate comes to rest on four small screws in the carriage. The screws set how far the pins stick up. So the height of a dot is set by a screw next to the pins, not by how stiff the frame is. Printing presses and label cutters use the same trick.

## One press, step by step

1. The carriage slides to the next cell. Each wheel turns to bring up its pattern. The die is up.
2. The press motor starts its turn. Two cranks pull two rods, and the rods pull the die bar down.
3. The die presses the paper down onto the pins. The dots form.
4. The sprung plate reaches its four stop screws, and the die stops with it. The rubber behind the die squeezes a little and takes up the rest of the movement.
5. The die goes back up. A sprung plate around the pins lifts the paper off them.
6. When a sensor says the die is clear, the carriage and wheels may move again.

One full turn of the motor makes one press, as in version 2.

## The embossing head

This is everything that rides on the carriage.

| Piece | How many | What it does |
| --- | --- | --- |
| Printed carriage body | 1 | Holds everything, and slides on one steel rail |
| Printed wheel | 2 | Eight sides, one for each pattern of three dots |
| Pin | 24 | A loose steel roller from a needle bearing. 1.5 × 19.8 mm, [a size sold in the US](#pins-you-can-buy-in-the-us). Its rounded end is the dot maker |
| Steel shaft collar | 2 | Sits inside the wheel. The pins stand on it, so they can't sink into plastic |
| Motor, NEMA 17, 40 mm long | 2 | The wheel goes straight on its shaft. No belt, no pulleys |
| Small bearing | 2 | Holds the far end of each motor shaft |
| Stop screw | 4 | The lift plate comes to rest here under the die. Turn it to change the dot height |
| Printed lift plate, with springs and screws | 1 plate | Keeps the paper just above the pins, peels it off after each press, and covers the pins |

The wheel can be round, because only the pins touch the paper. A press on one wheel covers three dots, and the two wheels sit 8 cells apart (50.5 mm), so both work on every press.

## The die

This is the part we had never settled. The answer proposed here is **four straight steel wires in a printed strip.**

- The wires run along the line of braille, above the paper. One wire runs on each side of each row of dots.
- The pins push the paper up into the gaps between the wires. The wires hold the paper flat between the rows.
- The wires' ends are bent up 10° into sloping holes in the strip, and glued. That holds them in, because the grooves are shallow.
- The wire is music wire, 1.0 mm thick, from a hobby shop. It is hard, smooth, straight, and costs a few dollars.
- The strip is 256 mm long with its mounting ears, so it lies corner to corner on the A1's bed. It is printed with the grooves facing up.
- The strip clips under the die bar with a strip of rubber behind it. The rubber lets the die sit flat on all four stops by itself.
- To try a different die, pull the strip out and slide another in. Nothing else changes.

**Why wires and not round holes?** A straight gap doesn't care where the carriage stops along the line. A round hole has to meet its pin within about 0.1 to 0.2 mm in both directions, every time. The wires only need to be right front to back, and the wheels don't move that way.

**What we don't know:** a dot made between wires is held on two sides, not all the way round. It may feel slightly longer along the line than a Perkins dot. That is the first thing to test.

| Die | Needs | For | Against |
| --- | --- | --- | --- |
| **Four wires in a printed strip** (first choice) | Printer, music wire | Cheapest. No machining. Forgives errors along the line | Dot held on two sides only |
| Printed grooves, no wire | Printer | Nothing to buy | Plastic edges will wear and round off |
| Steel strip with round holes, laser cut | An online order | Holds each dot all round | Every cell must line up. A new hole pattern for each cell size |
| Metal bar with cut grooves (version 2's anvil) | An online order | Hardest wearing | Custom metal again |
| Perkins brailler die, $8.95 | Nothing | Known good dots | Only one cell. Use it to compare dots on the bench |

## Why the numbers look better

| Question | Version 2 | Version 3 |
| --- | --- | --- |
| How much shallower is a full cell than a single dot? | About 0.21 mm, 44% of a dot | About 0.03 mm, 6% of a dot |
| Custom metal parts | 2 | 0 |
| Belts | 4 | 1 |
| Motor sizes | 2 | 2. Four 40 mm ones, three of them already owned, and one 60 mm one. All are NEMA 17 |
| Motors on the moving carriage | 3 | 2 |
| Time to print a line, at 10 to 12 presses a second | About 4.5 s | About 5 to 5.5 s. With one wheel, 7 to 8 s |

- The first row is the important one. The press squeezes the head against its own stops, so bending in the bar, arms, and side plates should no longer change the dots.
- The die presses with about 240 N (*assumed*: six dots at 30 N each, and a third more).
- A [published test](http://www.inacomm2013.ammindia.org/Papers/026-inacomm2013_submission_236.pdf) found that good dots on ordinary braille paper took 8 to 10 mJ each. That works out to a peak of roughly 32 to 40 N, a little above our 30 N guess.
- The same test found that stiff rubber behind the die made the dots better, and that 50 pages barely changed it.

## How many parts

The version 3 machine has **205 pieces**, counting the electronics box, control panel, wiring parts, and sensors. The wires themselves aren't counted. The whole of version 2 was 419. The table compares the areas that both models have drawn the same way, before the electronics box was added.

| Group | Version 2 | Version 3 |
| --- | --- | --- |
| Moving head, with wheels and pins | 80 | 56 |
| Press, die bar, and die | 15 | 37 |
| Carriage belt drive | 9 | 8 |
| Frame, paper feed, covers, guards, and fans | 158 | 64 |
| Shared screws, nuts, and washers | 66 | Counted above |
| **Total before the electronics box** | **328** | **165** |

The electronics box and control panel add 25 pieces. They also replace the feed motor's cover and its two screws, so the total goes up by 22, to 187. The wiring adds 7: three diodes, a small fuse holder, and three connectors. That makes 194. The sensors add 11, which makes 205: four sensors, three small magnets, and four tiny electronic parts that aren't drawn.

- **Screws, nuts, and washers:** 80, down from 174 in the whole of version 2.
- **Printed parts:** 22 pieces of 15 kinds, about 2.7 kg of PETG plus supports. Version 2 had 58 kinds.
- **Bearings on the moving head:** 2, down from 14.
- **Pins:** 24 in both.

**Be fair to version 2:** the head and press together only drop from about 103 pieces, with their motor screws, to 93. Most of the saving is in the frame, covers, and guards. What the new head really buys is no custom metal, three belts fewer, a lighter carriage, and dots that no longer depend on a stiff frame.

**That is 10 under the target of about 215,** and just under half of version 2's 419.

**Why not fewer?** The first drawing had 153 pieces. A hazard check then added 12: a cover for the paper motor (now the electronics box), four heat switches, a second hood switch, and their screws. They are listed under [Safety](#safety) and should not be left out.

## The rest of the machine

The head is only part of the problem. Of version 2's 419 pieces, 174 are screws, nuts, and washers, and 45 belong to the two feed covers. The control panel, hood, flat paper exit, and wire channels are drawn.

- **One hood instead of many guards.** One hood covers the die bar, with two cut-off switches. It also covers the feed pins and holds the paper on them. Version 2 had two feed covers, two windows, and four switches.
- **One kind of screw.** M3 wherever possible, with few lengths. Snap fits and slots for anything that carries no load.
- **Wire channels printed into the base,** in place of 29 separate clips, bars, and mounts. See [the wiring](#the-wiring).
- **One fan, not two.** The wheel motors should run cool enough without one, at about 53 °C. The press and belt motors would reach about 74 and 88 °C, so they need its air.
- **No easel.** Pages come out flat at the back.
- **A plainer control panel.** Stop, Info, Paper, and Go stay. The shaking pulse pad behind Go was 14 pieces, and it's left out for now. It told a deaf-blind user what the machine was doing, so that user gets no signal from the machine until something replaces it.

## The electronics box

One printed box on the left side does three jobs. It holds the electronics, it covers the paper-feed motor, and its top is the control panel. Stop's wires never leave the box. Version 2 used a separate console, power box, and motor cover.

| Where | What is there |
| --- | --- |
| Top, front to back | Info (round), Paper (square), Go (tall rectangle), then Stop (large, red, on a yellow patch). Braille and print are to the left of Info, Paper, and Go, and behind Stop |
| Back | Power inlet, main fuse, USB socket, and power switch, labeled ON, OFF, and USB in braille and print. A raised bar marks ON |
| Inside | Motor board, Wi-Fi board, relay, 5 V converter, ground connector, and beeper |
| Outer side | A lid with sloped louvres, held by a lip and two screws |

- **Pieces:** 2 printed parts, 8 screws, and 15 bought parts.
- **Printing:** flame-retardant (V-0) PETG, printed solid. About 464 g for the box and 84 g for the lid. Neither needs supports, and both fit the A1.
- **Cooling:** the machine's one fan pushes air out through the side plate, past the motor board, and out through the lid. Nobody has measured the temperature. The relay in the drawing is rated only to 55 °C, so measure inside the box before trusting it.
- **Buttons:** Info, Paper, and Go can be told apart by shape as well as by label.
- **Wall power never enters the box.** The sealed, listed 24 V supply stays outside.

**Strength, by computer only.** The first drawing was far too flexible, so ribs, a thicker bottom, and larger screws were added. The number of pieces didn't change.

| What was tried | Result | Target |
| --- | --- | --- |
| A slap on Stop, 150 N (34 lb) | 5.0 times the strength needed. Bends 0.4 mm | 3 times, 0.5 mm |
| A very hard slap on Stop, 500 N (112 lb) | 1.51 times. Bends 1.3 mm | 1.5 times, 2 mm |
| Lifting the whole machine by the box, 80 N (18 lb) | 2.7 times. Bends 1.3 mm | 2 times, 2 mm |
| The side plate behind the box, in the 150 N slap | 4.5 times. Bends 0.4 mm | 3 times, 1 mm |
| The side plate with the box's weight, pressing dots for 4 days at 50 °C | 3.2 times. Bends 0.29 mm | 2.5 times, 0.3 mm |

- These are estimates for well-made prints. They leave out the lid, repeated slaps, and heat in the box. A poorly printed box could break at about half of the very hard slap.
- Stop sits outside the machine's feet. By hand calculation, a push over about 120 N (27 lb) tips the machine. The box's flat bottom is 0.8 mm above the table to catch it.

### Measure before printing the box

Some sizes came from data sheets, and some are guesses. Buy these parts first and measure them:

1. **Motor board:** where its corner holes are. The maker doesn't give sizes. Measured from the maker's picture of the V3.0, the two at the power terminals are about 9.7 mm in from the short edge, and the two at the USB end about 3.5 mm. All four are about 3.5 mm from the long edge. An earlier drawing used 3.7 mm everywhere, which was wrong at the power end.
2. **Relay:** the size of its base, and the height with the wires pushed on. There is about 10 mm between it and the lid, so it needs right-angle connectors.
3. **USB socket:** its hole size, and how deep it goes. This part is a guess.
4. **Buttons, power switch, power inlet, and fuse holder:** their hole sizes.

### The motor board

**Stay with the FYSETC Spider, and buy the V3.0.** Buy the one with the STM32F446 chip, not the "V3.0 H7". It costs about $40, runs five motors with room to spare, fits the box, and uses the same chip pins as the V2.3, so most of our program should carry over.

| Board | Size | Price | Verdict |
| --- | --- | --- | --- |
| **FYSETC Spider V3.0** | 155 × 77 mm | About $40 | Best fit |
| BTT Octopus or Octopus Pro | 160 × 100 mm | About $50 to $84 | The backup. Too tall for the box as drawn, and its pins differ |
| BTT SKR 3 | 110 × 85 mm | About $83 | Smaller, but the low-level program would have to be rewritten |
| BTT Manta M5P | 138 × 95 mm | About $46 to $66 | A slower chip, and built around a Raspberry Pi |
| Five separate motor drivers | | | More parts and more wires |

**Three differences from the V2.3 matter.** The motor sockets are numbered one lower. Two of the sensor sockets give 5 V. The drivers' logic also runs on 5 V. The [wiring plan](Version%203%20Wiring%20Plan.md#motor-board-sockets) has the new socket table.

### Which filament

| Filament | Use it for | Why |
| --- | --- | --- |
| **PETG** | The machine's printed parts | The strength checks were done for PETG at up to 50 °C |
| **PETG rated UL 94 V-0** | The electronics box and its lid, about 550 g | It holds the power wiring, and covers a hot motor. One 1 kg spool is enough |
| SUNLU PLA+ 2.0 | The test kit and trial fits, at room temperature | It softens at about 54 °C, and a motor without the fan's air may pass 80 °C. It isn't flame-rated. The kit's strength tests, run again with ordinary PLA, came out at 2.8 to 3.5 times |
| Kexcelled flame-retardant PLA | Not in the machine | It softens at about 60 °C, and layers hold together only about half as well as the plastic itself. The seller says V-0, but the maker's data sheet shows no flame test |

## The wiring

The [wiring plan](Version%203%20Wiring%20Plan.md) lists every wire, connection, and check. In short:

- **One ring of wire cuts the motors' power.** It goes out along the front, round the machine through Stop, both hood switches, and all four heat switches, and back along the rear.
- The two sides of the ring are kept at least 99 mm apart outside the box, so they can't rub through and skip the switches.
- **Grooves, channels, and tie points are printed into parts that were already there.** The wiring adds 7 pieces and no screws.
- **The fan now runs on 5 V,** so it keeps cooling after Stop.
- **The hood switches changed** to a type with a published rating for 24 V DC.

Drawing it found one real clash. The left hood switch's wires would have rubbed on the paper feed's turning hub, so they now leave through the bottom of their trough.

**Checked by computer only.** No drawn cable cuts into another part, and the head, wheels, and hood still clear everything as they move. The head's cable loop isn't in that check, because the drawing can't bend it. The new channels need no print supports, though the two body halves still need a few in the same places as before. Every strength test was run again and still passes. The closest is the very hard slap, at 1.51 against a target of 1.5.

## The motors

The machine needs five motors. The project lead owns three NEMA 17s (BESJMYT, 2.1 A) and six small NEMA 14s (STEPPERONLINE, 26 mm, 0.4 A). **Use the three owned NEMA 17s on the wheels and the paper feed, and buy two: one 60 mm for the press, and one 40 mm for the belt.** The two cost about $25.

| Job | Motor | Drive current to start with | Why |
| --- | --- | --- | --- |
| Press | 60 mm NEMA 17, 2.1 A, 0.65 N·m, **to buy**, such as the 17HS24-2104S | 1.05 A | About 1.7 times the push it needs, or 2 times at 1.25 A |
| Both wheels | Owned, 40 mm | 0.65 A | Hold as well as any 40 mm motor, and stay near 53 °C |
| Paper feed | Owned, 40 mm | 1.2 A moving, half that when still | 3.7 times the pull it needs with light drag, 1.2 times with heavy drag |
| Belt | 40 mm NEMA 17, 1.5 A, 0.45 N·m, **to buy** | 0.85 A | A longer one would stick out through the back wall |

**What changed on December 28, 2026.** The owned motors were sold as 59 mm long with 0.76 N·m of holding strength. The project lead confirmed that they are **40 mm** long. A 40 mm motor usually holds only about 0.45 N·m, so the listing's strength probably belongs to a longer motor. On the press, that would leave only about 1.15 times the push it needs. That's too close, so the press gets a motor that is known to be longer.

**You may not need to buy the 60 mm one.** Test an owned motor first, once the motor board is here:

1. Set it to 1.05 A and hold it still.
2. Clamp an arm on its shaft, and hook a scale on it 100 mm from the middle of the shaft.
3. Pull slowly, and write down where it slips.

| It slips at about | Then |
| --- | --- |
| 230 g | It's an ordinary 40 mm motor. Buy the 60 mm one for the press |
| 330 g or more | It's as strong as the 60 mm one. Use it on the press, and buy two 40 mm ones instead. Its heat still has to be measured |

### The owned motors' drawing

From the seller, supplied by the project lead. The [picture](images/besjmyt-nema17-drawing.webp) is kept for reference, and this table has everything on it.

| Feature | Size |
| --- | --- |
| Body | 42.3 mm square at most, 40 mm long at most |
| Shaft | 23 mm long, give or take 0.5, from the motor's face. 5 mm wide, with a flat that leaves 4.5 mm |
| Raised ring on the face | 22 mm wide, 2 mm high |
| Screw holes | Four M3, 31 mm apart, at least 4.5 mm deep |
| Wires | Four, 24 AWG, 1010 mm long, leaving at the back end |
| Plug | 4-pin, 2.54 mm. In order: black, green, red, blue |
| Coils | Black is A+, green is A−, red is B+, blue is B− |

The 23 mm shaft still reaches right through each wheel's far bearing.

**Why not the small ones?** On the wheels they get hot, or hold only about a third as hard. On the belt they'd add over a second a line. On the paper feed they're too weak if the paper drags. Keep them for something else.

## The sensors

There are four, and none needs a screw. The machine finds five things with them.

| Finds | Sensor | Where | How it works |
| --- | --- | --- | --- |
| **Both wheels' start** | One magnetic sensor | In the head's front wall, between the wheels | Each wheel has a small magnet in its rim. The sensor sees it pass. One wheel turns at a time |
| **The die is up** | One magnetic sensor | In the left side plate | A magnet in the left push rod faces the sensor only while the die is up |
| **The head's start** | One slot sensor | In a socket on the left side plate | A printed finger on the head blocks its light |
| **The paper's edge** | One reflecting sensor | Behind a small window in the curved front edge, 20.6 mm before the feed pins | It sees light bounce off the paper |

A fifth signal tells the program whether the motors have power. It comes from three tiny parts on a plug, not from a sensor.

- **One sensor for two wheels** saves a sensor, a cable, and a socket. When both wheels rest on a pattern, it reads nothing.
- **A loose wire is meant to stop the machine.** With the press sensor unplugged, the die never reads "up", so nothing may move. With the paper sensor unplugged, it reads "no paper".
- **Magnets go in with the south pole facing out.** The sensor doesn't see the other pole. Test each one against a sensor before gluing it.
- **Small magnets are dangerous if swallowed.** Two can pull together through the gut. Each wheel's magnet is now sealed inside the plastic: pause the print at 7.1 mm, check which way the south pole faces, drop it in with a dot of glue, and carry on. The push rod's magnet is glued, and the side plate is too close for it to come out. Buy exactly three, and lock up any spares.
- **Print the head in a dark or solid color.** The sensor's light might pass through a thin, pale finger.

By calculation, the wheel sensor gets 24 to 33 mT, and it needs 20. The press sensor lets go after the push rod drops 0.6 to 1.4 mm, and the die meets the paper at 1.3 mm. That second one is close, so it must be tried and adjusted on the real machine. The sums are in [`analysis/v3_sensor_check.py`](analysis/v3_sensor_check.py). They leave out stray magnetism from the motors, which nobody has measured.

**Checked by computer only.** The head, wheels, and hood still clear everything as they move, with the finger inside the slot sensor. Every strength test was run again and passes. The closest are the very hard slap, at 1.51 against a target of 1.5, and the head, which bends 0.096 mm against a limit of 0.1.

## Other ways to make dots

| Method | Verdict |
| --- | --- |
| Keep version 2, and add stop screws | Fixes the shallow dots. Keeps nearly all the parts |
| One wheel, pressed twice per cell | Good way to start. About 7 to 8 s a line. The second wheel bolts on later |
| One solenoid that strikes each dot, as in BrailleRAP | Fewest parts and about $250 to $350. One dot at a time, so slow and loud |
| Three solenoids on a carriage, striking up into a bar | Simple. Solenoids that hit hard enough run hot, and the noise is a problem in a classroom |
| Two rollers with pins and pockets | Pins on a turning roller hit the paper while the next pattern is being chosen |
| A C-shaped clamp around the paper's edge | It can't reach the middle of a page |
| Wheels above the paper, die below | The dots point down, where they snag as the paper feeds |
| Round-pit dies that travel above the paper | Needs a second rail and belt, and very exact alignment |
| Die bar pushed straight down in slots, with the shaft above it | Runner-up. About six fewer parts than the hinged arms, but a sliding fit in plastic wears, and a loose fit moves the rows |

## Safety

The die bar presses with about 240 N, which is about 54 lb. It could crush or pierce a fingertip, so the guards are part of the design and not an extra.

- **Hood.** It is meant to cover the bar, arms, rods, shaft, and feed pins whenever the motors have power. The gap where the paper passes is drawn at 3.5 mm or less.
- **Two hood switches, one at each end,** wired one after the other. Opening the hood is meant to cut the motors' power through the same relay as the red stop button, with no program involved. Each switch is set with a small screw, and both must be set and tested on the real machine.
- **Loading paper.** Press Stop, then open the hood. Paper goes on the pins with the hood open and the motors off. The closed hood holds it there.
- **Four heat switches,** normally closed, about 65 °C, on the feed, press, belt, and head motors. They are wired in the same chain, so heat is meant to cut the power even if the program stops working.
- **Cover on the feed motor.** It sits where a left hand goes, and could get hot enough to burn. The electronics box now covers it. The program should also halve its current when the paper isn't moving.
- **Power.** The red stop button, fuse, ground wires, and sealed, listed 24 V desktop supply stay as they are in version 2. Never use an open supply with bare mains screws. The electronics box must be flame-retardant plastic.
- Pins are covered by the lift plate whenever the die is up.

**A hazard check was done on the drawing on December 27, 2026.** It found a bare hot motor, open feed pins, too few heat switches, one touchy hood switch, and die wires with almost nothing holding them. The drawing was changed for each one. That check can miss things. It could not cover the electronics box or wiring, because they weren't drawn yet. 

**A second check was done on December 28, 2026,** on the whole drawing, with the box, wiring, and sensors. A fresh reviewer did it, working only from the files. It can miss things too.

| What it found | What changed |
| --- | --- |
| Two rubbed-through wires, or stuck hood switches, could leave the press powered with the hood open. Testing only Stop wouldn't show it | A daily test of the hood as well as Stop, a monthly test of each switch, and a request that the program insist on the daily one. [The steps](Version%203%20Wiring%20Plan.md#every-day-and-every-month). **The weakness itself is still there** |
| The first power-up steps were version 2's, for guards that this machine doesn't have | Version 3 has [its own steps](Version%203%20Wiring%20Plan.md#first-power) |
| Only glue held the magnets in the spinning wheels | They are sealed inside the plastic |
| "Motors have power" could read wrong if its plug came off | A rule for the program. It isn't written yet |
| A bare diode lead was drawn 0.5 mm from a live wire | Moved to about 3.5 mm away, and it must be covered |
| No step checked the supply's + and − | Now the first check |
| Nothing said what holds the 24 pins in the wheels | Glue each one, then tug it with pliers. One that slid out could jam a wheel |

These are still open:

- **The hood's two switches can both fail the same way.** Whoever checks the design should decide whether it needs a [real interlock switch](Version%203%20Wiring%20Plan.md#a-choice-for-whoever-checks-this-a-real-interlock-switch).

- The press motor can push far harder than 240 N into a jam, perhaps over 1,000 N near the bottom of its stroke. Set its current no higher than it needs. The second reviewer allowed for how much the parts bend, and estimated about 370 N at 1.05 A, or 620 N if the current were wrongly set to 2.1 A. That was for a slightly stronger motor than the one now planned. The parts were tested at 240 N, with room to spare for about 600.
- Nobody has measured temperatures, airflow, or noise.
- With the shaking buzzer left out, a deaf-blind person gets no warning before the machine moves. That makes the hood's cut-off matter more.
- Cutting music wire throws sharp ends. Wear eye protection.

Someone qualified must check the design before anyone uses it.

## What changes in the firmware

Most of it carries over. The Wi-Fi board stays the same, and so do the motor board's chip pins. The V3.0 board prints different [socket numbers](Version%203%20Wiring%20Plan.md#motor-board-sockets). One turn of the press is still one press. These numbers change:

| Setting | Version 2 | Version 3 |
| --- | --- | --- |
| `EMBOSSER_WHEEL_SPACING_UM` | 26500 | 50500. The left column then waits 8 cells, not 4 |
| `EMBOSSER_CARRIAGE_TRAVEL_UM` | 225000 | At least 240000 |
| `EMBOSS_STEPS_Y_ROTATION_UM` | 31750 | 127000, because the feed motor drives the shaft directly |
| Motor currents and timing | For small wheel motors | Press 1.05 A, wheels 0.65 A, belt 0.85 A, feed 1.2 A, to start with |
| Wheel start | One sensor each | One shared sensor. Turn one wheel at a time. The middle of the pulse is midway between two patterns, and it differs for the two wheels |
| Die is up | Slot sensor | Magnetic sensor. Low means up. Also count steps, and stop if it changes at the wrong step |

No firmware has been changed yet. Version 2's still matches version 2.

## Cost

**Roughly $640, or $500 to $780.** This is a sketch from version 2's price list, not a quote, and the design isn't final. It leaves out shipping, tax, paper, and tools.

| Group | Version 2 | Version 3 (rough) | Why it changes |
| --- | --- | --- | --- |
| Custom metal | $90 | $0 | None left |
| Belts, pulleys, bearings, pins, die wire | $124 | $65 | Three belts and six pulleys fewer |
| Screws, nuts, inserts | $88 | $45 | Fewer joints |
| Rod, springs, feet, small metal | $79 | $30 | Two plain 8 mm rods |
| Wire, sensors, small electronics | $143 | $100 | Shorter runs, fewer switches. Least certain |
| Filament and rubber | $170 | $100 | Three spools |
| Rail, bars, windows, glue | $107 | $71 | |
| Fans, hood switches, and heat switches | $46 | $25 | One fan, two hood switches, four heat switches |
| Motors | $44 | $25 | Two to buy. Three are already owned |
| Boards, power supply, stop button, relay, power switch | $180 | $180 | Kept on purpose |

The last row is the floor. The boards, listed supply, and safety parts cost about $180 in any version. Starting with one wheel saves about $30.

## Double-check of the whole machine

Done on December 28, 2026, by reading the whole model and redoing the sums. The same assistant that drew the machine did it, so it isn't an independent check. No fix added a part.

| What was wrong | What changed |
| --- | --- |
| The press motor was counted on for more strength than a 40 mm motor usually has | [A 60 mm motor on the press](#the-motors) |
| The wheels were drawn for 19.5 mm pins. The size sold is 19.8 mm, so their tips would have been level with the top of the plate that is meant to cover them | The wheels sit 0.3 mm lower, and the floor under them is cut 0.8 mm deeper |
| The four screws that hold the head to its rail block would have hit the bottom of their holes just as they got tight, and might not have gripped | They now stop 0.5 mm short |
| The die's edge had 0.08 mm to spare before the line above, but the paper can move about 0.1 mm more or less than it should | The die is 0.6 mm narrower. It now has 0.38 mm to spare |
| Nothing could tighten the belt | The belt motor slides up to 2 mm before its two screws are tightened |
| The hood switches had no 24 V DC rating on their maker's current data sheet, and the table could have held their levers down after the hood opened | [A better switch of the same size](Version%203%20Wiring%20Plan.md#the-hood-switches), set 4 mm lower |

**Checked, and it held up:**

- The dots come out the right way round, with dot 1 at the top left as the page is read.
- The head can go 2 mm past each end of its travel before it touches anything.
- With the die down and the head at either end, nothing touches that shouldn't.
- Every motor screw stops at least 0.5 mm short of the bottom of its hole.
- All 11 strength tests were run again, and all pass. The closest are the very hard slap, at 1.51 against a target of 1.5, and the head, which bends 0.096 mm against a limit of 0.1.

**Found, and still to settle on the real machine:**

- **The two shafts.** Only small screws grip the plain 8 mm rods. In a jam a rod could slip, and the die bar would then come down crooked. File a small flat on each rod where a screw presses.
- **The press cam on its motor.** Only the flat on the motor's shaft turns it. If it's loose it will knock and wear, so it must be a firm push fit. Check it after the first week.
- **Clearing a jam.** With the power off, the only way to free the die is to open the hood and lift the bar by hand. At the very bottom of its stroke that may not work, and nothing yet says what to do then.
- **One check gave no answer.** The computer couldn't test every moving part against every other part at every position at once. Each motion was tested by itself, plus seven mixed positions.

## What could go wrong

1. **The dots may not feel right.** Test the die by hand before building anything else.
2. **The press motor is about strong enough.** It has about 1.7 times the push it needs, and the usual rule is 2. That rests on the seller's numbers and on a guess of 30 N a dot. It can take more current if a dot needs more, but then a jam is worse.
3. **The pins' tips may be too flat.** A half-ball tip leaves 0.11 mm of spare room beside the 1.0 mm wires. Pins sold as "rounded" can be much flatter, and then the wires pinch the paper. See [the pins](#pins-you-can-buy-in-the-us).
4. **The rows must line up** with the die within about 0.15 mm, front to back. Each wheel can slide about 0.5 mm along its motor's shaft before its lock screw is tightened, so set each one against the die. The die's flat edge has 0.38 mm to spare before it reaches the line above.
5. **Paper has to come off the pins every time.** The lift plate does that, and it relies on small springs.
6. **Heat.** With no fan, the estimate is 61 to 93 °C for the press motor and 71 to 113 °C for the belt motor. In the fan's air it is 46 to 71 °C and 52 to 84 °C. PETG softens near 69 °C, so the belt motor is the one to watch.
7. **The printed parts only just pass.** The computer strength checks on the arm, head, rod, side plates, and hood all pass, most by a small margin. The left side plate and hood must be printed solid. They leave out screws, heat, and months of repeated pressing.
8. **The program must never turn a wheel while the die is down.** The pins would hit the lift plate.
9. **Someone may own a patent on this.** An earlier design, [WO2009065115A1](https://patents.google.com/patent/WO2009065115A1/en), described an embossing wheel, a full-length grooved anvil, and moving either one toward the other. It is listed as no longer in force, but newer patents exist. Have the college's technology transfer office look before selling anything.

## Order of work

1. **Print the [test kit](#the-test-kit) and press one cell by hand.** Compare its dots with a Perkins page and pick the die.
2. Correct the force, wire size, and stop height in this proposal from what the kit shows.
3. Build the head with **one wheel** and the press on a board, with no paper feed. Measure dot height for one dot and for a full column.
4. The rest of the machine is now drawn: electronics box, wiring, sensors, and controls. Have the whole thing checked again.
5. Build with one wheel. Add the second wheel when the first one works.

## The test kit

The [test kit](https://claude.ai/artifact/JZVCMyrGiK6fYgfgTLeAKG) presses one braille cell by hand, with the same pins and wires as the machine. It is private to the project lead until shared. Its Build it tab has the assembly steps. It has not been printed yet, so nobody knows how good its dots will be.

**Print:** one pin block and three presses, all on one A1 plate, with no supports. About 222 g of PETG.

**Buy:** at least 12 loose needle rollers, NRA 1.5 × 19.8 mm, so that you can pick 6 that match. Also 4 M3 × 8 set screws, 1 plain steel washer about 1 in wide with a 1/4 in hole, and music wire in 1.0 mm and 0.8 mm.

**Also needed:** super glue, a 1.5 mm hex key, a flat ruler no wider than 25 mm, hard-wire cutters, safety glasses, a non-slip mat, a kitchen scale, and a bathroom scale that shows the weight as it changes. A drill and a diamond file are needed only if the pin tips must be rounded.

The presses are told apart by touch. One notch is 1.0 mm wire, two notches is 0.8 mm wire, and three notches is printed ridges with no wire.

| Question | What to do |
| --- | --- |
| Set the dot height | Lay the ruler on the pins. Turn each stop screw up until it touches the ruler, then down one full turn (0.5 mm) |
| Which die is best? | Press all six dots with each press, at the same weight. Feel each one, next to a Perkins page |
| How hard is one dot? | Leave one middle-row pin in. On the kitchen scale, press to 2, 3, then 4 kg. Write down the first full dot |
| How hard is a full cell? | On the bathroom scale, press to 15, 20, then 25 kg |
| What height is best? | Turn all four stops a quarter turn at a time. Down makes taller dots. Stop when the paper tears |
| How far off line can the rows be? | Slip strips of copy paper behind the press, one at a time. Each is about 0.1 mm. Write down when the dots go bad |

Move the paper 2 cm along for each try. The flat part of the die would crush a cell that is closer.

### Hazard check of the kit

Done on the drawing on December 28, 2026. It can miss things, and someone qualified should look at the kit before it's used.

| What could hurt someone | What changed |
| --- | --- |
| The paper strip was 9 cm long. After one move, the hand holding it was at the edge of the press | The strip is now 20 cm. Hold only its far ends |
| A full cell takes about 23 kg of push (an estimate). The kit could slide on a smooth scale | A non-slip mat goes under it, on the floor or a low table. Push straight down, and stop at 25 kg |
| That push is too much for a kitchen scale | The steps say to use the bathroom scale for a full cell |
| Flat or sharp pin ends could cut the paper and spoil the test | The steps say which pins to use, and which end goes up |
| Six loose steel pins are a choking hazard | Count them back in, and keep them from small children |
| Super glue can get hot on cotton or tissue | The steps say not to wipe it with either |

The strength checks were run again. The printed ridges and the springy post pass, on paper, with 2.5 and 2.6 times the strength they need. The wire press shows about 2 times at 40 kg, but the computer marks that result as rough.

### Pins you can buy in the US

The 19.5 mm roller in the first drawing isn't a stock size. Sellers list 15.8 and 19.8 mm. The kit was resized around 19.8 mm, and it also takes 20 mm dowel pins.

| Pin | Where | Use it in the kit? | Use it in the machine as drawn? |
| --- | --- | --- | --- |
| **NRA 1.5 × 19.8 mm needle roller** (first choice) | 123Bearing, about $2 each, 12 in stock | Yes | Yes. The machine is now drawn around it. The two wheels' pins pass 0.9 mm apart |
| 1.5 × 20 mm hardened dowel pin, DIN 6325 | Metric & Multistandard, or a pack of 100 on Amazon | Yes, but the ends are flatter | No. The longest ones could make the two wheels touch |
| NRA 1.5 × 15.8 mm needle roller | 123Bearing, about $1 each | Not without another resize | Only with a bigger collar in each wheel |
| Anything marked NRB | | No. The ends are flat | No |

Prices and stock come from search results, so check them before you order.

**Two things to know before trusting a pin:**

- **"Rounded" isn't always round.** The [standard](https://cdn.standards.iteh.ai/samples/20526/79dcd9fc5d484828b2137ef6155f45eb/ISO-3096-1996.pdf) allows anything from half a ball to almost flat. A dowel pin's end is in between. With 1.0 mm wire, half a ball leaves 0.11 mm of room for the paper, but a standard dowel pin is 0.06 mm too wide. If the dots look pinched, round the tips in a drill, or use the 0.8 mm wire.
- **Pins differ in length.** Rollers may be up to 0.33 mm short, and a dot is only 0.48 mm tall. Pick pins that match. The machine needs 24 that match, so its pins may have to be sorted.

## Decisions from the project lead

- **Speed:** about 5 seconds a line is fast enough, so version 3 keeps both wheels.
- **Paper exit:** pages come out flat at the back. The sloped reading easel is dropped.
- **Buzzer:** left out for now (December 28, 2026). The shaking pulse pad is not in version 3. The small beeper stays.
