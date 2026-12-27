# Version 2: printed parts version (archived December 27, 2026)

This is the printer-only embosser redrawn for a home 3D printer, as it stood before work began on [version 3](../../Version%203%20Proposal.md). It is kept as a finished design to go back to. Please don't edit it. Version 1, with the custom metal frame, is in [machined-v1](../machined-v1/README.md).

| What | Where |
| --- | --- |
| Full 3D model, stress tests, shopping list, and build steps | [Archive copy of the model](https://claude.ai/artifact/W7mCm44wLihnEqXsdcMHc2). It is private to the project lead until shared. All 157 design files were copied from version `1798408105-67f3` of the [working model](https://claude.ai/artifact/Eipirz6H4o728h1W76qs2x). Only the title was changed. |
| Why it was redrawn, printed arms, heat, grounding, cost | [Printed Parts Proposal at commit `f427a03`](https://github.com/grahamthetvi/Graham-Braillatron/blob/f427a03e253da3b93bb12339671d65992bd57ba6/mobile-braille-embosser/mechanical/Printed%20Parts%20Proposal.md) |
| Build guide | [Embosser Skeleton Build Guide at commit `f427a03`](https://github.com/grahamthetvi/Graham-Braillatron/blob/f427a03e253da3b93bb12339671d65992bd57ba6/mobile-braille-embosser/specs/Embosser%20Skeleton%20Build%20Guide.md) |
| Head design, pictures, and safety reviews | [Embossing Head Design Exploration at commit `f427a03`](https://github.com/grahamthetvi/Graham-Braillatron/blob/f427a03e253da3b93bb12339671d65992bd57ba6/mobile-braille-embosser/mechanical/Embossing%20Head%20Design%20Exploration.md) |
| Sources and prices | [Sources at commit `f427a03`](https://github.com/grahamthetvi/Graham-Braillatron/blob/f427a03e253da3b93bb12339671d65992bd57ba6/mobile-braille-embosser/mechanical/Sources.md) |
| Sizing, strength, and heat math | [`analysis/` at commit `f427a03`](https://github.com/grahamthetvi/Graham-Braillatron/tree/f427a03e253da3b93bb12339671d65992bd57ba6/mobile-braille-embosser/mechanical/analysis) |
| 3D view of the inside, with the wiring | [`viewer/` at commit `f427a03`](https://github.com/grahamthetvi/Graham-Braillatron/tree/f427a03e253da3b93bb12339671d65992bd57ba6/mobile-braille-embosser/viewer) |
| Firmware that matches it | [`firmware-embosser/` at commit `f427a03`](https://github.com/grahamthetvi/Graham-Braillatron/tree/f427a03e253da3b93bb12339671d65992bd57ba6/mobile-braille-embosser/firmware-embosser) |

The links with a commit number always show that day's files, whatever changes later.

## What it is, in short

- Two eight-sided pin wheels ride on a carriage under the paper. A motor on the carriage lifts both wheels into a fixed metal bar with grooves, called the anvil.
- Two custom metal parts are left: the motor plate and the anvil. Everything else is printed or bought.
- The 3D model has 419 pieces. 174 of them are screws, nuts, and washers.
- Estimated cost when archived: about $1,070, or $800 if everything goes well and $1,570 if it doesn't.

## What was still open

- **It has never been built.** It was designed and checked on a computer.
- The force for each dot (30 N) is a guess. Nobody has tested it on real paper.
- A full cell of six dots would come out shallower than a single dot. The press squeezes the whole frame, and the frame gives by about 0.2 mm, which is nearly half of a dot.
- The open items in the safety reviews still apply to it.

## Why version 3 was started

Too many parts and too high a price. Version 3 keeps the wheels and tries to do the rest with far fewer pieces.
