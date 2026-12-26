# Sources for the printed embosser

Every web page used for the printed version: motor heat, materials, fire safety, and prices. The design itself is explained in the [proposal](Printed%20Parts%20Proposal.md).

- **Prices** were looked up on December 25, 2026, in US dollars. They change, so check before you buy.
- **Calculations** made for this project are in [`analysis/`](analysis/). They are estimates, not measurements.
- A link here is not an endorsement. Some of these pages were read only as search summaries, and those are marked *summary*.

## Heat and motors

| Used for | Source |
| --- | --- |
| Three large motors: 1.5 A, 2.3 ohm, size, torque | [NEMA 17, 17HS15-1504S-X](https://www.omc-stepperonline.com/nema-17-bipolar-45ncm-63-74oz-in-1-5a-42x42x39mm-4-wires-w-300mm-pin-connector-17hs15-1504s-x) |
| Two small motors: 0.8 A, 6.8 ohm, size, torque | [NEMA 14, 14HS13-0804S](https://www.omc-stepperonline.com/nema-14-bipolar-1-8deg-18ncm-25-5oz-in-0-8a-5-4v-35x35x34mm-4-wires-14hs13-0804s) |
| Airflow of the two fans | [Noctua NF-A6x25 5V](https://noctua.at/en/products/fan/nf-a6x25-5v/specification) |
| Price of a small stick-on heat sink | [Bondtech heat sink](https://www.3djake.com/bondtech/heatsink) |
| Flat 65 °C heat switch for the carriage motor (*summary*; listings disagree, so test yours) | [Plastic-case four-pack](https://www.walmart.com/ip/4-Pack-KSD9700-Thermostat-65C-Normally-Close-N-C-Temperature-Switch-250V-5A-Thermal-Switch-Protector-Plastic-Temperature-Controller/19978823215), [another listing](https://www.amazon.com/clp/B0BLL97DV2) |

## Plastics

| Used for | Source |
| --- | --- |
| What the Bambu Lab A1 can print | [A1 FAQ](https://wiki.bambulab.com/en/a1/manual/faq), [A1 specification](https://cdn.shopify.com/s/files/1/0635/8247/0318/files/A1_Spec_EN_1.pdf) |
| PLA strength and softening | [Bambu PLA Basic data sheet](https://cdn.shopify.com/s/files/1/0380/5149/files/Bambu_PLA_Basic_Technical_Data_Sheet.pdf) |
| PETG strength and softening | [PETG HF data sheet, copied by a reseller](https://botland.com.pl/img/art/inne/25540_karta_produktu.pdf) |
| Flame-rated PETG strength | [ROSA3D PET-G V0 FR data sheet](https://cdn.shopify.com/s/files/1/1339/4265/files/TDS_PET-G-V0-FR_ROSA3D_EN.pdf) |
| Flame-rated PETG softening | [Fiberlogy PETG FR V0](https://fiberlogy.com/en/product/petg-fr-v0-filament/) |

## Flame rating and fire sprays

| Used for | Source |
| --- | --- |
| What V-0 and HB mean | [UL 94 ratings explained](https://texasinjectionmolding.com/blog/ul-94-flame-ratings/) (*summary*), [another guide](https://www.protolabs.com/resources/blog/flame-retardant-thermoplastics-and-ul-classifications/) (*summary*) |
| Plain PETG resin: HB when thin, V-2 at 3 mm. A maker's warning that this doesn't carry over to printed parts | [COEX black PETG](https://coex3d.com/products/black-petg) (*summary*), [PETG data sheet](https://storage.ua.prom.st/2754661_petg_datasheet.pdf) (*summary*) |
| Flame-rated PETG was tested as printed samples and suits electronics housings. Print settings | [Prusa: PETG V0](https://help.prusa3d.com/article/petg-v0_1050343) |
| A clear fire spray that its maker says doesn't work on plastic | [Flame Off FAQ](https://flameoffcoatings.com/faq) |
| Another spray that its seller says doesn't suit non-porous materials such as PVC | [Safelincs fire-retardant spray](https://www.safelincs.co.uk/product/fire-retardant-spray) (*summary*) |
| How the electronics safety standard sorts circuits: under 100 W, limit the spread of fire. Over 100 W, add a fire enclosure of V-1 or better | [UL slides on IEC 62368-1](https://www.psma.com/sites/default/files/uploads/tech-forums-safety-compliance/presentations/psma62368-12017june7fin.pdf), [UL questions and answers](https://www.ul.com/resources/iec-62368-1-ask-engineers-question-and-answer-page) (*summary*), [a test report](https://www.sintrones.com/wp-content/uploads/2025/12/IEC-62368-1.pdf) (*summary*) |
| Advice to makers on flame-rated filament | [All3DP](https://all3dp.com/1/3d-printing-with-flame-retardant-materials/) (*summary*), [Duet3D forum](https://forum.duet3d.com/post/332943) (*summary*) |

The standard itself was not read. It costs money, and it covers products sold to the public.

## Prices

| Part | Source |
| --- | --- |
| Flame-rated PETG | [Prusament black](https://www.prusa3d.com/product/prusament-petg-v0-jet-black-1kg/), [natural](https://www.prusa3d.com/product/prusament-petg-v0-natural-1kg/) |
| Plain PETG | [Elegoo multipack deal](https://slickdeals.net/f/20492694-4-pack-1kg-pla-petg-1-75mm-3d-printer-filament-spool-bundles-various-colors-from-35-99-free-shipping) |
| Controller board and drivers | [Fysetc Spider](https://west3d.com/products/fysetc-spider-motherboard-32bit-controller-board), [TMC2209 drivers](https://west3d.com/products/tmc2209-stepper-motor-driver-drivers-fysetc) |
| Wi-Fi board | [ESP32-S3 DevKitC-1](https://www.digikey.com/en/products/detail/espressif-systems/ESP32-S3-DEVKITC-1-N16/22320677) |
| 24 V power supply | [Mean Well GST90A24-P1M](https://www.digikey.com/en/products/detail/mean-well-usa-inc/GST90A24-P1M/7703720) |
| Stop button | [Higher price](https://zoro.com/idec-emergency-stop-button-hw1b-v402-r/i/G909259407), [lower price](https://octopart.com/part/idec/HW1B-V402-R), [its contact ratings](https://www.mouser.com/datasheet/2/650/HWSeries_us-2886982.pdf) |
| Stop button that was turned down | [Schneider XB5AS8444](https://www.tme.com/us/en-us/details/xb5as8444/panel-mount-switches-standard-22mm/schneider-electric/), [its contact rating](https://www.se.com/mk/en/product/ZBE102/single-contact-block-harmony-xb4-silver-alloy-screw-clamp-terminal-1nc) |
| Relay and socket | [Omron LY2](https://www.digikey.com/en/products/detail/omron-automation-and-safety/LY2-DC24/126867), [AutomationDirect 782-2C-24D](https://www.automationdirect.com/adc/shopping/catalog/relays_-z-_timers/electro-mechanical_relays/782-2c-24d), [relay and socket specifications](https://cdn.automationdirect.com/static/specs/78relays.pdf) |
| Window switches and power switch | [Omron D3V](https://www.edinventory.com/parts/d3v-165-1c25_omron), [Carling V2D](https://thepartsdirect.com/part/v2daa60b00000000~carlingtechnologies) |
| Linear rail | [West3D](https://west3d.com/products/west3d-printing-mgn12h-1r-300-350-400-linear-rails-with-carriages), [Digmach](https://www.digmach.com/products/mgn12h-linear-rail) |
| Aluminum extrusion | [2040 on eBay](https://www.ebay.com/itm/323374059923), [2020 on eBay](https://www.ebay.com/itm/ZYLtech-2020-Aluminum-T-Slot-Aluminum-Extrusion-400mm-CNC-3D-Printer-silver-/323324746127), [2040 from the maker](https://www.zyltech.com/2040-t-slot-aluminum-extrusion-pre-cut-lengths-300mm-2000mm/), [2020 from the maker](https://www.zyltech.com/2020-t-slot-aluminum-extrusion-pre-cut-lengths-300mm-2000mm/) |
| 5 V converter | [eBay listing](https://www.ebay.com/itm/192525046902) |
| Cut metal | [SendCutSend sample prices](https://sendcutsend.com/pricing/) |

## Ordering the two metal parts

- [SendCutSend 6061 thicknesses](https://sendcutsend.com/materials/6061-aluminum) and [laser cutting](https://sendcutsend.com/materials/laser-cut-aluminum)
- [JLCCNC](https://jlccnc.com/), an example of an online CNC shop

## Braille

- [Perkins "Die, Braille" listing](https://brailler.perkins.org/products/die-braille), found through the history of [punch-point](https://github.com/b-47/punch-point)
- [Index Basic-D flyer](https://www.d.umn.edu/~lcarlson/atteam/reports/brailler/index/Flyer_INDEX_BasicV5.pdf), for comparison with a commercial embosser
