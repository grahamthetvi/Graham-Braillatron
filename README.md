# Graham Braillatron

A braille embosser that students and teachers can build: send it a braille file, and it embosses the page.

![The embosser from four sides: a low machine with a flat paper table, a beam with an orange braille nameplate, a sloped surface where the finished page comes out, and a control panel on the right with a large red stop button](mobile-braille-embosser/mechanical/images/embosser-views.png)

**New here? Start with the [Embosser Skeleton Build Guide](mobile-braille-embosser/specs/Embosser%20Skeleton%20Build%20Guide.md).** The printer-only embosser is the default build. It is designed but not built yet, and its firmware has run only on simulated machines.

**Which version?** The guide, the pictures, and the firmware here are for version 2, the printed parts version, which is now [archived](mobile-braille-embosser/mechanical/archive/printed-v2/README.md). [Version 3](mobile-braille-embosser/mechanical/Version%203%20Proposal.md) keeps the pin wheels and aims for far fewer parts. It is still a proposal, so don't buy parts for either one yet.

## Two builds, one project

| | **Braillatron embosser (default)** | Braillatron notetaker |
| --- | --- | --- |
| What it is | A braille printer | A notetaker with braille keys, apps, speech, and a screen that can also emboss |
| Send it work by | USB or Wi-Fi, as a `.brf` file | Typing on it, or USB |
| Runs on | FYSETC Spider and ESP32-S3 | Orange Pi 3B, MKS Monster8, Arduino Micro |
| Build guide | [Embosser Skeleton Build Guide](mobile-braille-embosser/specs/Embosser%20Skeleton%20Build%20Guide.md) | [Skeleton Prototype V5.1 Build Guide](mobile-braille-embosser/specs/Skeleton%20Prototype%20V5.1%20Build%20Guide.md) |
| Design | [Embossing Head Design Exploration](mobile-braille-embosser/mechanical/Embossing%20Head%20Design%20Exploration.md) | [Master Software Architecture V9](mobile-braille-embosser/specs/Master%20Software%20Architecture%20V9.md) |
| Code | [`firmware-embosser/`](mobile-braille-embosser/firmware-embosser/) | [`daemon-dietpi/`](mobile-braille-embosser/daemon-dietpi/), [`firmware-arduino/`](mobile-braille-embosser/firmware-arduino/) |

Both stay in the project and share the same [print contract](mobile-braille-embosser/shared/print_contract.md). To try the notetaker's software on a Linux PC with a USB keyboard, use the [developer guide](mobile-braille-embosser/README.md). It needs no Pi or Arduino.

## Repository layout

```
Graham Braillatron/
├── mobile-braille-embosser/
│   ├── mechanical/            Embosser: head design, pictures, and sizing math
│   ├── firmware-embosser/     Embosser: programs for the motor board and the Wi-Fi board
│   ├── README.md              Notetaker: developer setup (bench keyboard, build, run)
│   ├── daemon-dietpi/         Notetaker: Pi UI, motion, keyboard, and connect daemons
│   ├── firmware-arduino/      Notetaker: Arduino Micro safety co-processor
│   ├── firmware-keyboard-bridge/  ESP32-S3 phone-to-USB-HID bridge (not the embosser)
│   ├── shared/                Serial protocol and print contract
│   ├── deploy/                DietPi bootstrap, systemd units, SD card prep
│   └── specs/                 Architecture and Pi SD image build guide
└── LICENSE                    MIT
```

## Quick links

### Embosser (default)

| Topic | Document |
| --- | --- |
| Build guide: parts, wiring, stages, checks | [Embosser Skeleton Build Guide](mobile-braille-embosser/specs/Embosser%20Skeleton%20Build%20Guide.md) |
| Head design, pictures, and safety review | [Embossing Head Design Exploration](mobile-braille-embosser/mechanical/Embossing%20Head%20Design%20Exploration.md) |
| 3D view of the inside, with the wiring (download and open) | [Look inside the embosser](mobile-braille-embosser/viewer/README.md) |
| **Version 3 proposal: fewer parts, and a die that comes down to the wheels** | [Version 3 Proposal](mobile-braille-embosser/mechanical/Version%203%20Proposal.md) |
| Version 2: printed parts in place of custom metal | [Printed Parts Proposal](mobile-braille-embosser/mechanical/Printed%20Parts%20Proposal.md) |
| Sources for the printed version: heat, materials, fire safety, prices | [Sources](mobile-braille-embosser/mechanical/Sources.md) |
| Archive of version 2, the printed parts version | [printed-v2](mobile-braille-embosser/mechanical/archive/printed-v2/README.md) |
| Archive of version 1, the machined version | [machined-v1](mobile-braille-embosser/mechanical/archive/machined-v1/README.md) |
| Embosser pipeline (`make check`) | [firmware-embosser/README.md](mobile-braille-embosser/firmware-embosser/README.md) |

### Shared by both builds

| Topic | Document |
| --- | --- |
| Print contract (geometry, BRF, status) | [shared/print_contract.md](mobile-braille-embosser/shared/print_contract.md) |
| Two-product map (draft) | [Two Product Draft](mobile-braille-embosser/specs/Two%20Product%20Draft.md) |

### Notetaker

| Topic | Document |
| --- | --- |
| Dev setup (no hardware) | [mobile-braille-embosser/README.md](mobile-braille-embosser/README.md) |
| Display architecture (wired vs wireless) | [mobile-braille-embosser/README.md#display-architecture](mobile-braille-embosser/README.md#display-architecture) |
| Pi SD image and deployment | [Pi SD Image Software Build Guide](mobile-braille-embosser/specs/Pi%20SD%20Image%20Software%20Build%20Guide.md) |
| Wi‑Fi and network setup (Pi) | [Pi SD Image Guide — Wi‑Fi and network connectivity](mobile-braille-embosser/specs/Pi%20SD%20Image%20Software%20Build%20Guide.md#wi-fi-and-network-connectivity) |
| connectd + app bring-up checklist | [Connectivity Follow-Up Checklist](mobile-braille-embosser/specs/Connectivity%20Follow-Up%20Checklist.md) |
| Software architecture | [Master Software Architecture V9](mobile-braille-embosser/specs/Master%20Software%20Architecture%20V9.md) (apps/protocol/OS; interconnect is V5.1 + `pins.h` + `printer.cfg`) |
| Prototype wiring & BOM | [Skeleton Prototype V5.1 Build Guide](mobile-braille-embosser/specs/Skeleton%20Prototype%20V5.1%20Build%20Guide.md) |
| Bench work still open | [Hardware Bring-Up To-Do](mobile-braille-embosser/specs/Hardware%20Bring-Up%20To-Do.md) |
| Serial protocol | [shared/protocol.md](mobile-braille-embosser/shared/protocol.md) |
| Phone-to-USB-HID bridge | [firmware-keyboard-bridge/README.md](mobile-braille-embosser/firmware-keyboard-bridge/README.md) |
| Arduino firmware build | [firmware-arduino/README.md](mobile-braille-embosser/firmware-arduino/README.md) |

## CI

Push and pull requests run `make check` and `make check-liblouis` from the repository root (daemon self-tests, then the embosser tests), compile both embosser programs, and compile the Arduino Micro firmware with `arduino-cli`. The phone-to-USB-HID bridge is not part of that AVR compile. See [.github/workflows/ci.yml](.github/workflows/ci.yml).
