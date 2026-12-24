# Embosser firmware

> **This code works out every move but cannot run a motor yet.** The step pulses, homing, sensors, and buttons are still to be written. The [Embosser Skeleton Build Guide](../specs/Embosser%20Skeleton%20Build%20Guide.md#part-6-firmware) lists what is done and what is left.

Host-testable C for the printer-only embosser: twin octagon wheels and one press. It takes a North American BRF job, fits it to the sheet, and turns each cell into carriage, wheel, press, and paper moves. The motor board is a FYSETC Spider, and one ESP32-S3 handles Wi-Fi and USB. Motor output is a struct of function pointers (`press`, `travel_x`, `feed_y`, `set_enable`, `home`).

## Files

| File | Job |
| --- | --- |
| [`embosser_head.h`](../shared/embosser_head.h) | Wheel spacing, column order, line length, page length |
| [`print_contract.h`](../shared/print_contract.h) | The BRF table, cell pitch, line advance, and status words, shared with the notetaker |
| [`embosser_link.h`](../shared/embosser_link.h) | Messages between the two boards |
| `emboss_job` | Reads BRF. Wraps long lines at a word and starts a new page after 27 lines. |
| `emboss_pipeline` | Decides each stop and press, homes first, and ejects a spoiled sheet |
| `emboss_steps` | Turns moves into step counts for sockets M3 to M7 |
| `emboss_cycle` | Times the carriage, wheels, press, and paper together, and checks the sensors |
| `emboss_radio` | The ESP32-S3 side. Sends one page at a time and repeats it if asked. |
| `emboss_spider` | The Spider side. Heartbeat, motor supply, faults. |

## Column order

Wheel B is on the right, so it reaches each cell first and makes dots 4, 5, 6. Wheel A makes dots 1, 2, 3 of the same cell after another 24 mm, which is four cells. At every stop one press does the right column of cell *n* and the left column of cell *n* − 4.

## Timing

`emboss_cycle` sits between the pipeline and the step pulses. At each stop:

1. The pins are clear, so the carriage and both wheels start together. The press turns slowly.
2. Once they have stopped and settled, the press goes fast through the paper.
3. The next stop starts only when the sensor shows the pins are clear again.

At the end of a line, the carriage returns while the wheels turn to blank. Their zeros are checked, and then the paper feeds. A sensor that disagrees, or a move that is late, is fault `motion`, and the page is printed again.

With the design figures (24 V, 40 mm carriage motor, 20 ms to settle), the simulated machine takes 4.33 s for 33 cells of sample text and 4.62 s for 33 full cells. The goal is under 5 s. These figures have not been measured on a machine.

The board still has to supply the functions in `emboss_board`, such as `move`, `press`, `pins_clear`, and `home`.

## After a stop

A stop, a missed heartbeat, or a jam leaves some cells with only one column, and a half cell reads as a different letter. Clearing the fault moves nothing. The next command homes the press, the wheels, and the carriage, in that order, and ejects the sheet. The ESP32-S3 then sends the whole page again. After a paper fault nothing is ejected, because the new paper was loaded by hand.

If the stop came while the paper was moving, or someone moved the paper by hand, the page top is no longer known. Someone has to line the paper up again before pressing Go.

## Known limits

- A message lost on the wires between the boards is dropped without a retry. A lost cell shifts the rest of its line.
- `emboss_steps` on its own runs the press and wheels one after the other. `emboss_cycle` overlaps them.
- The speeds in `emboss_cycle_design` are calculated. Start slower on the bench.

## Tests

From this directory, or from the repository root (after the daemon check):

```bash
make check
```

`emboss_pipeline_test` drops every dot where the wheels really are and reads the sheet back. `emboss_link_test` runs both boards against each other and stops the machine at every press of a page. `emboss_steps_test` checks step counts, including 40 pages of paper feed. `emboss_cycle_test` runs a simulated machine: it checks that nothing moves while the pins may be in the paper, that a full line takes under 5 seconds, and that a stuck or unplugged sensor or a missed step stops the job.
