# Version 3 wiring plan

**Status:** drawn December 28, 2026. Nothing has been built, wired, or measured. Someone qualified in electrical and machine safety must check this plan, and the finished wiring, before the first power-up.

The cables are drawn in the [version 3 model](https://claude.ai/artifact/PaBhQYcvukL5HCQJyPMCrX), which is private to the project lead. The routes, lengths, and sums come from [`analysis/v3_wiring_check.py`](analysis/v3_wiring_check.py). For version 2, use the [build guide](../specs/Embosser%20Skeleton%20Build%20Guide.md) instead.

## The main idea

The cut-off chain is **one ring of wire**. All the current for the motors runs through it. It leaves the electronics box at the front, goes round the machine through every safety switch, and comes back into the box at the rear.

- Opening any switch in the ring is meant to cut the motors' power. No program is involved.
- The wire going out and the wire coming back stay on opposite sides of the machine. The drawing keeps them at least 98 mm apart outside the box. If they rubbed through and touched, the switches between them would do nothing, and nobody would know.
- Stop has two contacts, one at each end of the ring. A single touch between the two sides of the machine would still leave one Stop contact working.
- Motor cables run only beside the rear half of the ring, which comes after Stop's first contact and both hood switches.

```
wall ─► 24 V supply ─► inlet ─► 4 A fuse ─► power switch ─┬─► the ring ─► relay ─► Schottky diode ─► motor board PWR IN +
                                                          └─► 1 A fuse ─► 5 V converter ─► both boards and the fan
```

## The ring, wire by wire

All of it is 18 AWG silicone wire. Each wire has its own braided sleeve. The cutting length is the drawn length plus about 100 mm, so dry-fit it before you cut.

| Wire | From | To | Way | Cut to |
| --- | --- | --- | --- | --- |
| W0 | Power switch | Stop, contact 1, rear end | Inside the box, on the lid side | 230 mm |
| W1 | Stop, contact 1, front end | Feed motor's heat switch | Inside the box, tied at the front bar | 250 mm |
| W2 | Feed motor's heat switch | Left hood switch | Out through the front hole, which no other wire uses | 200 mm |
| W3 | Left hood switch | Right hood switch | Snapped into the front groove | 470 mm |
| W4 | Right hood switch | Press motor's heat switch | Out through the front hole in the right plate | 230 mm |
| W5 | Press motor's heat switch | Belt motor's heat switch | Back in through the small rear hole, then across the shelf | 270 mm |
| W6 | Belt motor's heat switch | Head's heat switch | Rear groove, then the head's moving cable | 600 mm |
| W7 | Head's heat switch | Stop, contact 2, rear end | Head's moving cable, rear groove, then its own rear hole into the box | 800 mm |
| W8 | Stop, contact 2, front end | Relay, both contacts' input side | Inside the box | 240 mm |

**Hood switches** close when they are pressed, because a shut hood holds them pressed. They have only two tabs, so they can't be wired to the wrong contact. **Heat switches and Stop** use normally closed contacts.

**Three pairs to watch,** all inside the box. Sleeve all four wires. Tie each one down separately, close to Stop's contacts.

| If these touched | What would stop working | Drawn apart by |
| --- | --- | --- |
| W0 and W8 | Everything, Stop included | 9.6 mm |
| W1 and W8 | The hood switches and all four heat switches. **Stop would still seem fine** | 11.5 mm |
| W0 and W7 | The same | 12.6 mm |

So testing Stop alone isn't enough. [Test the hood every day too](#every-day-and-every-month).

## The relay

| Relay tab | Connects to |
| --- | --- |
| Contact 1, in | W8 |
| Contact 1, out | Schottky diode, then PWR IN + |
| Contact 2, in | W8 |
| Contact 2, out | Coil + |
| Coil + | Contact 2 out, and Go's first pole. The other side of that pole goes to W8 |
| Coil − | Ground |
| Across the coil | 1N4007 diode, stripe to coil + |

- Pressing Go pulls the relay in, and its own second contact holds it in. When the ring opens, it drops out and is meant to stay out until someone presses Go again.
- If someone holds Go down while the hood shuts, the motors get power straight away.
- Use right-angle push-on connectors. There is about 10 mm to the lid. [Which wires share one](#how-each-wire-is-joined).
- **Schottky diode:** 10SQ050 or similar, stripe toward the board. It gets warm. Hang it in the wire, 10 mm from plastic and other wires.
- **Surge diode:** 5KP24A across PWR IN, stripe to +.
- **Cover both bare leads of the 1N4007** with heat-shrink, right up to its body. One lead is ground, and W8 passes 3 to 4 mm away.
- **The surge when Go is pressed.** The motor board's capacitors fill all at once, through the ring and the relay. Nobody has measured it. The hood switches are already closed by then, which is easier on them than closing onto it. If it measures over 10 A, which is the hood switches' limit, add an inrush limiter in the wire after the relay. That would be one more part.

## Everything else

| Cable | Wires | Way | Goes to |
| --- | --- | --- | --- |
| Press motor | 4 | Large rear hole in the right plate, shelf, rear channel, rear slot in the left plate | Board socket M6 |
| Belt motor (carriage) | 4 | Shelf, rear channel, rear slot | M2 |
| Both wheel motors, and the wheel sensor | 8 and 3 | Loop from the head to the floor tie, rear channel, rear slot | M4 and M5. Sensor to X-MIN |
| Paper-feed motor | 4 | Stays in the box | M3 |
| Fan, 5 V | 2 | With the press motor's cable | 5 V connectors |
| Ground wires | 3 | One from the press motor, belt motor, and lower bar. One from the wheel motors. One from the feed motor | Ground connectors |
| Paper sensor | 4 | Down the front wall, its own groove below the front wire's, and its own hole in the left plate | See [the sensors](#the-sensors) |
| 5 V, buttons, beeper, and the link between the boards | | Stay in the box. Not drawn | See below |

- **Sleeve the head's cable loosely, and use bare silicone wires, not a jacketed cable.** It flexes on every line. It needs **228 mm** between the tie on the head and the tie on the floor. The bend is about 29 mm in radius. Shorter would pull at the far left.
- **The three motors already owned** come with leads about 1 m long, in stiff 24 AWG wire. The paper feed's needs no joint. For the two on the head, cut the leads short at the ledge and join them to silicone wire there, because stiff wire tires when it bends on every line.
- **Their colors, from the seller's drawing:** black and green are one coil, and red and blue are the other. Keep each pair side by side in the board's plug. Check with a meter: the two wires of a coil beep to each other, and to nothing else.
- **Their plugs don't lock.** Fit the plugs that the motor board's sockets are made for.
- **The model doesn't show that loop moving.** By calculation it stays 36 mm clear of the left plate. At the far right about 120 mm of it hangs loose above the floor, so watch it there by hand before any power.
- **The fan is now a 5 V one.** It runs whenever the machine is on, so it keeps cooling after Stop or a heat trip, and it needs no program. Its airflow hasn't been checked against the heat estimate.
- **Ground each metal part that wires run past.** A chafed + wire should then blow a fuse and not go unnoticed. Put each ring terminal under one of the motor's own back screws.

## How each wire is joined

Chosen December 28, 2026. Nothing has been crimped, and the room for each connector was checked only in the drawing.

**The rule: crimp or clamp the cut-off ring, and solder only parts that have bare legs.** Every joint in the ring can then be checked by hand, with a tug and a meter that beeps, without looking at it.

| Joint | Used for | How to make it |
| --- | --- | --- |
| **Push-on connector,** fully covered in plastic | Hood switches, relay, power switch, main fuse, and buttons | Crimp it to the wire, then push it onto the tab |
| **Crimp splice,** the kind that shrinks and seals | Both leads of all four heat switches, the wheel motors' wires at the ledge, and the small fuse to the converter | Crimp both ends, tug, then warm it until it seals |
| **Fork,** covered | Stop's four screws. The maker doesn't allow rings there | Crimp, then tighten to the figure on Stop's leaflet |
| **Pin** | PWR IN + and − on the motor board | Crimp, then clamp it under the screw |
| **Ring** | Ground wires, under the motors' back screws | Crimp |
| **Lever connector** | The shared ground and 5 V wires | Strip 11 mm, push it in, and shut the lever |
| **Board plug** | Motors, sensors, and the Wi-Fi board's pins | Crimp small metal contacts and click them into the plug |
| **Solder** | Only the three diodes, three resistors, the capacitor, the sensors, the beeper, and the fan's thin wires | Solder a wire to each leg, then cover it with heat-shrink |

### Which connector goes where

Connectors come in colors. **Red** takes one 18 to 22 AWG wire. **Blue** takes two 18 AWG wires together. Never put more than two in one.

| Place | Connector |
| --- | --- |
| Hood switches, 2 tabs each | Red push-on for **2.8 × 0.5 mm** tabs (sold as 0.110 × 0.020) |
| Info, Paper, and Go | The same red ones. Two on Info, two on Paper, four on Go |
| Power switch and main fuse | Push-on for 6.3 mm (0.250) tabs, straight. Red, except the switch's outgoing tab, which is blue and holds W0 and the 1 A fuse's lead |
| Relay, 6 tabs | Push-on for 6.3 mm (0.250) tabs, **right-angle** |
| Stop, 4 screws | Red fork for a 3.5 mm screw, no wider than 6.9 mm |

**The relay's six tabs.** Every wire is 18 AWG, and "the diode" is the 1N4007 with an 18 AWG tail soldered to each leg.

| Tab | Wires | Color |
| --- | --- | --- |
| Contact 1, in | W8, and a short link to contact 2, in | Blue |
| Contact 2, in | That link, and the wire to Go | Blue |
| Contact 1, out | The motor supply wire | Red |
| Contact 2, out | A short link to coil +, and the diode's striped end | Blue |
| Coil + | That link, and the wire back from Go | Blue |
| Coil − | Ground, and the diode's plain end | Blue |

**At PWR IN,** solder a tail to each leg of the 5KP24A. Then crimp each tail into a blue pin, together with the supply or ground wire. Its bare leg and a wire under the same screw could work loose.

### Four rules for joints that last

- **Tug every crimp.** First make three spare ones of each kind and hang 4.5 kg (10 lb) from each. If one slips, the tool or the size is wrong.
- **Never put solder on a wire that will be crimped, or go under a screw.** Solder slowly squashes, and the joint works loose.
- **No solder in the head's moving cable.** Solder makes a stiff spot, and the wire breaks beside it. Fold the wheel motors' thin 24 AWG ends double before crimping them.
- **Hold the wire down within 3 cm of each joint,** so a pull never reaches it.

### The two USB leads

- **Feed 5 V to both boards through USB plugs with bare ends.** Buy USB leads that end in two loose wires, 24 AWG or thicker, and put those in the 5 V lever connectors.
- **On the Wi-Fi board, use the socket marked UART.** The computer's socket at the back goes to the one marked USB. The maker says to power that board through its USB sockets **or** its 5 V pin, never both. Leave the 5 V pin empty. The maker's diagram shows a one-way diode at each socket, so the machine shouldn't push power into a computer.
- **This holds for the ESP32-S3-DevKitC-1.** Copies differ, so check the board you buy.

### The Wi-Fi board's pins

The pins are the same as [version 2's](../specs/Embosser%20Skeleton%20Build%20Guide.md#buttons-and-beeper-on-the-esp32-s3), without the pulse pad on GPIO15.

- Single push-on contacts hold only by friction. When everything works, put a small dab of hot glue on each.
- Use three ready-made jumper leads for the link between the boards.
- **The beeper must run on 3.3 V and 15 mA or less.** It then connects straight to its pin and ground. The first drawing listed a 5 V, 30 mA one, which is too much for a bare pin.

### Tools

| Tool | For | Rough price |
| --- | --- | --- |
| Ratchet crimper with changeable jaws: one for red and blue covered connectors, and one for small open contacts (28 to 20 AWG) | Every crimp in the machine | $35 to $60 (*estimate*) |
| Wire stripper, 28 to 16 AWG | All wires | $15 (*estimate*) |
| Soldering iron and heat-shrink | The parts with bare legs | $25 (*estimate*) |
| Meter that beeps | Every check in this plan | $20 (*estimate*) |
| Luggage scale | Testing crimps | $10 (*estimate*) |

Plan on 25 red splices, 15 of the small red push-on connectors, 6 forks, and 10 each of the rest. That includes spares.

### Lever connectors in the box

Four of the same five-way kind.

| Connector | Wires |
| --- | --- |
| Ground 1, on the wall | Inlet −, PWR IN −, relay coil −, converter input −, link to Ground 2 |
| Ground 2, on the floor | Link, right-hand ground wire, head ground wire, feed motor ground wire, one spare |
| 5 V + | Converter +, Wi-Fi board's USB lead, motor board's USB lead, fan, one spare |
| 5 V − | Converter −, Wi-Fi board's USB lead, motor board's USB lead, fan, one spare |

### Motor board sockets

**These are for the Spider V3.0 with the STM32F446 chip.** Its motor sockets are numbered from M0. On the V2.3 they start at M1, so version 2's table would put every motor one socket off.

| Motor | V3.0 socket | Same socket on V2.3 |
| --- | --- | --- |
| Belt motor (carriage) | **M2** | M3 |
| Paper feed | **M3** | M4 |
| Wheel A, dots 1, 2, 3 | **M4** | M5 |
| Wheel B, dots 4, 5, 6 | **M5** | M6 |
| Press | **M6** | M7 |
| Leave empty | **M0, M1, M7** | M1, M2, M8 |

- **X-MAX and Y-MAX supply 5 V on the V3.0, not 3.3 V.** Take a sensor's 3.3 V from a MIN socket. Leave Z-MAX's supply jumper off.
- Set the 5 V jumper to **USB5V**. Leave BED-IN, the plug beside M0, and the DIAG jumpers empty.
- Never plug or unplug a motor while it has power.
- These facts were read from the maker's diagrams. Check them against the board in your hand.

## The sensors

What they are and where they sit is in [the proposal](Version%203%20Proposal.md#the-sensors). Use thin silicone wire, 26 to 28 AWG. Each sensor pulls its signal wire down to ground, and the board's own pull-up holds it high the rest of the time. "Motors have power" is the exception: the board measures its voltage.

| Signal | V3.0 socket | Supply | Low means | Unplugged reads as |
| --- | --- | --- | --- | --- |
| Both wheels' magnets | **X-MIN** | 3.3 V from this socket | A wheel's magnet is passing | No magnet. The search for the start fails, and the machine stops |
| Die is up | **Z-MIN** | 3.3 V from this socket | The die is up | Die not up. Nothing may move |
| Motors have power | **X-MAX** | None. Signal and ground only | No power | No power |
| Paper | **Y-MAX** | 5 V, for the two lights only | Paper is there | No paper |
| Head at its start | **Z-MAX** | None. Leave its jumper off | The head is away from the start | At the start. The program must see it change when the head moves |
| Spare | **Y-MIN** | | | |

- **The two lights share one resistor.** Y-MAX 5 V goes to a 180 Ω resistor, then the paper sensor's light, then the head-start sensor's light, then ground. That is about 14 mA. Put the resistor at the board's end of the wire.
- **Never connect 5 V to a signal wire.**
- **"Motors have power" needs care in the program.** That pin is read as a voltage and has no pull-up. If the plug came off, it would float, and could read as anything. Before each reading, the program should set the pin to pull down for a moment, then measure. Unplugged then reads as "no power". Test it with the plug out.
- **Magnetic sensors:** Allegro A1122LUA-T. Its marked face looks at the magnet, and the magnet's south pole looks back. Leg 1 is supply, leg 2 is ground, and leg 3 is signal. The data sheet shows which end leg 1 is.
- **Motor supply signal:** motor board PWR IN + through 75 kΩ to X-MAX's signal, with 10 kΩ and a 100 nF capacitor from the signal to ground. Take the + from the board's side of the Schottky diode. Cover the 75 kΩ resistor's whole length, because one end is at 24 V.
- **Cover every bare leg with heat-shrink.** The head-start and press sensors' legs come out inside the electronics box.
- The paper sensor's wire has its own groove and hole. It stays 2.6 mm or more from the ring's wires.

## Parts this adds

| Part | Count | What to look for |
| --- | --- | --- |
| Hood switch | 2 (already counted) | Omron **SS-5FL111-3T**, with the T for push-on tabs. [Why this one](#the-hood-switches) |
| Heat switch | 4 (already counted) | KSD9700, 65 °C, normally closed, in an **insulated** case. Buy one whose data sheet gives a **DC** rating. One maker's sheet says 10 A at 24 V DC. Many list only AC |
| Small fuse holder | 1 | Inline, with a 1 A slow fuse, 32 V DC or more |
| Diodes | 3 | 1N4007, 10SQ050, 5KP24A |
| Five-way lever connector | 3 more, 4 in all | WAGO 221-415 or similar |

| Magnetic sensor | 2 | Allegro A1122LUA-T, the kind with three legs |
| Small magnet | 3 | 6 × 3 mm disc, N35. Buy no spares, or lock them up |
| Slot sensor | 1 | Vishay TCST1103 |
| Reflecting sensor | 1 | Vishay TCRT5000 |
| Resistors | 3 | 180 Ω, 10 kΩ, 75 kΩ |
| Capacitor | 1 | 100 nF |

Every tie point, groove, and channel is printed into parts that were already there. No clips or mounts were added.

### The hood switches

This plan first named the Omron SS-10GL and gave it a 24 V DC rating. **Omron's current data sheet gives that switch no useful DC rating.** The SS-5FL111-3T is the same size and suits this job better:

| | SS-10GL, before | SS-5FL111-3T, now |
| --- | --- | --- |
| DC rating | None given | 5 A at 30 V, for a plain load. No figure for motors |
| Gap between open contacts | 0.5 mm | 1 mm or more. Omron offers it for safety cut-offs |
| Tabs | Three, so it could be wired backward | Two |
| Surge it can stand | 15 A | 10 A |
| Working life | 50,000 presses | 100,000 presses |

- **It moved down 4 mm.** The old drawing showed the switch only while pressed. When let go, its lever could have sprung up against the underside of the table before the switch opened. The new place leaves room even for the worst switch the data sheet allows.
- **It needs a little more lift to open:** up to about 1.8 mm at the hood's peg. The 6 mm drill bit test below still applies.
- **Current.** Version 2's worst case works out to about 3.0 A through this ring. Measure the real current. If it passes 2.5 A, lower the motor currents.
- **It is still a small spring switch.** It doesn't replace [an interlock switch](#a-choice-for-whoever-checks-this-a-real-interlock-switch), and no shop's stock was confirmed.

## Order of work

1. Put each wire in its sleeve and label both ends in braille and print, W0 to W8.
2. Lay W3, W6, W7, and the motor cables in the two body halves **before** the side plates go on. You can't reach the grooves afterward.
3. Screw each hood switch in place first, with a short L-shaped hex key. Then push its two connectors up through the slot under it. The front wire (W3) goes on the tab nearer the middle of the machine.
4. Tie every cable within 3 cm of both ends where the drawing has a tie slot.
5. Close the ring in the box last.
6. With no power, slide the head from end to end by hand, turn both wheels and the feed, and open and shut the hood. Nothing should pull, rub, or catch.

## Checks before power

First, before anything is connected, plug the supply into the wall on its own and measure it. It should read 23 to 25 V, with + on the pin that the inlet expects. If + and − are swapped, don't use it.

Then unplug the supply. Use a multimeter that beeps.

1. Fit both fuses, turn the power switch on, shut the hood, and release Stop. Inlet + to W8 should beep.
2. Open each of these alone, and check that it goes quiet: Stop, the hood, and one lead of each heat switch.
3. **Test the two hood switches one at a time.** Press one lever by hand with the hood up. It should stay quiet, because the other is open.
4. **Test Stop's two contacts one at a time,** by bridging one with a clip lead. The other should still go quiet when Stop is pressed. Take the clip lead off.
5. Check for wires that touch. Disconnect both leads of one switch at a time. The two loose wires should not beep to each other.
6. Inlet + to PWR IN + should stay quiet, because the relay is open.
7. Press Stop. Inlet + to the converter's input should still beep.
8. Minus should beep to every grounded metal part. No + point should beep steadily to minus.
9. The 5 V side should never beep to inlet + or PWR IN +.

10. **Set the hood switches.** Each hood peg has a screw at its tip, reached with the hood open. Turn it out a little, shut the hood, and listen. Repeat until the switch just clicks as the hood shuts, then turn it out one more half turn. Now lift the hood slowly. Each switch should click open **before a 6 mm drill bit fits between the hood and the table.** Test each side alone.

## First power

**Unplug both boards from everything,** and keep hands out of the machine. These steps are version 3's own. Don't use version 2's, because it has different guards.

1. Fit both fuses, shut the hood, press Stop, and plug in.
2. Check for 5.0 to 5.1 V at the converter's output.
3. Release Stop. The wire to PWR IN + should stay at 0 V.
4. Press Go. That wire should read about 24 V and stay there.
5. Do each of these in turn. The wire should drop to 0 V, stay there after you put things back, and come on again only when you press Go.
   - Press Stop.
   - Lift the hood just enough for the 6 mm drill bit.
   - Lift the hood fully.
   - Turn the power switch off and on.
6. **Prove each hood switch alone.** Lift the hood and hold one switch's lever down with a pencil. Press Go. The wire should stay at 0 V. Then do the other side.
7. Pull one lead off each heat switch in turn, with the power off each time. Go should do nothing.

If any step fails, unplug the machine and find out why before you go on.

## Every day, and every month

- **Every time you open the hood:** press Stop first. The hood switches are the backup, not the off switch.
- **Every day, first thing:** with the machine ready and still, lift the hood. The motors should lose power, and stay off after it shuts, until you press Go. Then do the same with Stop. If either fails, unplug the machine and don't use it.
- **The program should ask for that test** each time the machine is switched on, watch the motors' power go away, and refuse to print until it has. Then nobody has to remember it. The program can't be the only check, because it relies on one signal wire.
- **Every month:** with the machine unplugged, repeat check 3 above, one hood switch at a time. The daily test can't find a single stuck switch, because the other one still works.

## A choice for whoever checks this: a real interlock switch

Both hood switches open by their own small springs. If a contact welds shut or a spring breaks, that switch stays on. Machines sold to the public often use an **interlock switch** instead. A key on the hood pulls its contacts apart by force, and a pencil can't easily fool it.

| | Two snap switches, as drawn | One interlock switch, such as the IDEC HS6B |
| --- | --- | --- |
| Pieces | 8, with their screws | About 6 |
| Cost | A few dollars | Roughly $80, from one shop's price in the UK, plus its key |
| Current it can switch | 5 A at 30 V DC, for a plain load | 2.3 A at 30 V DC, so the motors' currents would need a lower limit |
| Size | 20 × 10 × 6 mm | 78 × 30 × 15 mm. A place for it hasn't been found |

It isn't drawn. It is the change most worth making before children use the machine.

## Still open

- The short sensor wires inside the box aren't drawn. Only the paper sensor's and the wheel sensor's own runs are.
- Real current, real temperatures, and how long the head's loop lasts.
- Where the screws are on Stop's contact blocks. The drawing guesses.
- How much room the right-angle connectors on the relay really need. Try one on the real relay before printing the box.
- The V3.0 feeds its drivers' logic 5 V. The program turns on a pull-up on those pins, which needs checking before the board is used.
- Whether to use an interlock switch on the hood.
