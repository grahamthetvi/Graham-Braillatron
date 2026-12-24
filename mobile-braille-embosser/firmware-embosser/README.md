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
| `emboss_radio` | The ESP32-S3 side. Sends one page at a time and repeats it if asked. |
| `emboss_spider` | The Spider side. Heartbeat, motor supply, faults. |

## Column order

Wheel B is on the right, so it reaches each cell first and makes dots 4, 5, 6. Wheel A makes dots 1, 2, 3 of the same cell after another 24 mm, which is four cells. At every stop one press does the right column of cell *n* and the left column of cell *n* − 4.

## After a stop

A stop, a missed heartbeat, or a jam leaves some cells with only one column, and a half cell reads as a different letter. Clearing the fault moves nothing. The next command homes the press, the wheels, and the carriage, in that order, and ejects the sheet. The ESP32-S3 then sends the whole page again. After a paper fault nothing is ejected, because the new paper was loaded by hand.

If the stop came while the paper was moving, or someone moved the paper by hand, the page top is no longer known. Someone has to line the paper up again before pressing Go.

## Known limits

- A message lost on the wires between the boards is dropped without a retry. A lost cell shifts the rest of its line.
- The press and wheels run one after the other here. Overlapping them is left to the step code.

## Tests

From this directory, or from the repository root (after the daemon check):

```bash
make check
```

`emboss_pipeline_test` drops every dot where the wheels really are and reads the sheet back. `emboss_link_test` runs both boards against each other and stops the machine at every press of a page. `emboss_steps_test` checks step counts, including 40 pages of paper feed.
