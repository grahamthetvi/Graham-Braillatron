# Sources for the printed embosser

Every web page used for version 2, the printed parts version: motor heat, materials, fire safety, and prices. The design itself is explained in the [proposal](Printed%20Parts%20Proposal.md). The pages used for [version 3](Version%203%20Proposal.md) are [at the end](#version-3-the-head-and-the-die).

- **Prices** were looked up on December 25 and 26, 2026, in US dollars. They change, so check before you buy.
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

*Summary* means the price was seen only in a search result. Parts not listed here are estimates, or have a search result whose page was not kept (ASA, the 100 mm belts, the brass bar).

| Part | Source |
| --- | --- |
| Flame-rated PETG, $50.99 a kilogram | [Prusament black](https://www.prusa3d.com/product/prusament-petg-v0-jet-black-1kg/), [natural](https://www.prusa3d.com/product/prusament-petg-v0-natural-1kg/) |
| Plain PETG, $13.99 | [Elegoo Rapid PETG](https://us.elegoo.com/products/rapid-petg-filament-1-75mm-colored-1kg) |
| NEMA 14 motor, $8.48 | [StepperOnline 14HS13-0804S](https://www.omc-stepperonline.com/nema-14-bipolar-1-8deg-18ncm-25-5oz-in-0-8a-5-4v-35x35x34mm-4-wires-14hs13-0804s) |
| NEMA 17 motor with 1 m lead, $9.13 | [StepperOnline 17HS15-1504S-X1](https://www.omc-stepperonline.com/nema-17-bipolar-45ncm-63-74oz-in-1-5a-42x42x39mm-4-wires-w-1m-pin-connector-17hs15-1504s-x1) |
| Controller board $39.99, drivers $4.99 each | [Fysetc Spider](https://west3d.com/products/fysetc-spider-motherboard-32bit-controller-board), [TMC2209](https://west3d.com/products/tmc2209-stepper-motor-driver-drivers-fysetc) |
| Wi-Fi board, $16.90 | [ESP32-S3-DevKitC-1 N8R8](https://www.makerfabs.com/espressif-esp32-s3-devkitc-1.html) |
| 24 V power supply, $30.80 | [Sager, GST90A24-P1M](https://www.sager.com/product/gst90a24-p1m-mean-well/5283209), [LCSC, $20.93](https://www.lcsc.com/product-detail/C19270044.html) |
| Stop button, $35 | [Twittlebit, HW1B-V402R](https://www.twittlebit.com/idec-hw1b-v402r), [contact ratings](https://www.mouser.com/datasheet/2/650/HWSeries_us-2886982.pdf) |
| Stop button that was turned down | [Schneider XB5AS8444](https://www.tme.com/us/en-us/details/xb5as8444/panel-mount-switches-standard-22mm/schneider-electric/), [its contact rating](https://www.se.com/mk/en/product/ZBE102/single-contact-block-harmony-xb4-silver-alloy-screw-clamp-terminal-1nc) |
| Relay $7.25, socket $5.00 | [AutomationDirect specifications and prices](https://cdn.automationdirect.com/static/specs/78relays.pdf) |
| Power switch | [V1B1 base without rocker, $8.69](https://thepartsdirect.com/part/v1b1s00b00000000~carlingtechnologies), [with rocker, $6.53, out of stock](https://thepartsdirect.com/part/v1b1s00bazc00000~carlingtechnologies), [rating codes](https://a.storyblok.com/f/287371792275337/x/b392896db2/carling-technologies-v-series-datasheet.pdf) |
| Window switch ratings | [Omron D3V data sheet](https://omronfs.omron.com/en_US/ecb/products/pdf/en-d3v.pdf) |
| Price of the roller version of the window switch, $3.48 | [LCSC D3V-165-1C25](https://www.lcsc.com/product-detail/C6533632.html) |
| 5 V converter, about $7.50 (*summary*) | [eBay listing](https://www.ebay.com/itm/192525046902) |
| Fans, $15.95 each | [Quiet PC, Noctua NF-A6x25 5V](https://quietpcusa.com/Noctua-NF-A6x25-5V-Quiet-Computer-Cooling-Fan-60mm) |
| Linear rail, $25.99 | [West3D MGN12H](https://west3d.com/products/west3d-printing-mgn12h-1r-300-350-400-linear-rails-with-carriages) |
| Extrusion, by length | [TNUTZ 2040](https://www.tnutz.com/product/exm-2040/), [ZYLtech 2040](https://www.zyltech.com/2040-t-slot-aluminum-extrusion-pre-cut-lengths-300mm-2000mm/) (*summary*) |
| 20-tooth pulleys | [West3D](https://west3d.com/products/pulleys-and-idlers-gt2-20t-gt2-16t) |
| 80-tooth pulley with 8 mm bore, $4 | [Phidgets](https://www.phidgets.com/?prodid=755) |
| Open belt, $0.49 per 100 mm | [West3D Gates belt](https://west3d.com/products/gates-gt2-open-belt-ll-2gt-6-6mm-wide-voron-v0-v1-v2-switchwire) |
| MR115 bearings, $0.99 each | [Fabreeko](https://www.fabreeko.com/products/honeybadger-bearings-for-voron) |
| 608 bearings, $0.71 each | [West3D](https://west3d.com/products/608zz-608-2z-bearings) |
| T-nuts, $0.17 each | [West3D](https://west3d.com/products/roll-in-drop-in-t-nuts-for-2020-extrusions-m3-3mm-and-m5-5mm-threads) |
| Screws and inserts, to judge the estimates | [Screws by the bag](https://west3d.com/products/ldo-black-screws-nuts-and-various-fasteners-black), [inserts](https://west3d.com/products/cnc-kitchen-heat-set-inserts-various-sizes) |
| Slotted sensor, $1.05 | [LCSC TCST1103](https://www.lcsc.com/product-detail/C89113.html) |
| Go switch, $0.44 | [LCSC SPPJ322300](https://www.lcsc.com/product-detail/C398940.html) |
| Heat switches, about $0.20 each. Check the mounting style | [LCSC KSD301, 60 °C](https://www.lcsc.com/product-detail/C156499.html), [KSD9700, 65 °C](https://www.lcsc.com/product-detail/C156511.html) |
| Polycarbonate 12 x 24 in, $19.49 | [Home Depot](https://www.homedepot.com/p/Falken-Design-12-in-x-24-in-x-1-8-in-Thick-Polycarbonate-Clear-Sheet-Falken-Design-PC-1-8-1224/308668849) |
| TPU, about $23 (*summary*) | [Overture TPU](https://overture3d.com/products/overture-tpu-filament) |
| 6801 bearings, 10 for $29.99 (*summary*) | [VXB](https://smallbearings.com/products/10-pack-premium-6801-2rs-12x21x5mm) |
| MR128 and 696 bearings | [MR128 ten-pack](https://www.walmart.com/ip/MR128-2RS-Ball-Bearings-8mmx12mmx3-5mm-Double-Sealed-Chrome-Steel-P6-10pcs/642557236) (*summary*), [MR128 sold singly](https://vxb.com/products/mr128zzs-shielded-miniature-bearing-8x12x3-5), [696](https://vxb.com/products/696-2rs-bearing-6x15x5-sealed-miniature) |
| 200 mm closed belt (*summary*) | [3D Printing Canada](https://3dprintingcanada.com/a/p/products/gt2-6mm-timing-belt-loop-200mm) |
| 5KP24A surge diode, about $0.62 (*summary*) | [LCSC](https://lcsc.com/product-detail/TVS_DOWO-5KP24A_C293984.html) |
| Braille paper, $43.78, not counted | [APH](https://www.aph.org/product/white-fanfold-tractor-feed-braille-transcribing-paper-8-5-x-11-inches-unpunched/) |
| Cut metal | [SendCutSend sample prices](https://sendcutsend.com/pricing/) |

## Ordering the two metal parts

- [SendCutSend 6061 thicknesses](https://sendcutsend.com/materials/6061-aluminum) and [laser cutting](https://sendcutsend.com/materials/laser-cut-aluminum)
- [JLCCNC](https://jlccnc.com/), an example of an online CNC shop

## Braille

- [Perkins "Die, Braille" listing](https://brailler.perkins.org/products/die-braille), found through the history of [punch-point](https://github.com/b-47/punch-point)
- [Index Basic-D flyer](https://www.d.umn.edu/~lcarlson/atteam/reports/brailler/index/Flyer_INDEX_BasicV5.pdf), for comparison with a commercial embosser

## Version 3: the head and the die

Looked up on December 27, 2026. *Summary* means only a search result was read.

| Used for | Source |
| --- | --- |
| How much energy a good dot takes, and that rubber behind the die helps | [S. Jain and others, CSIR-CMERI, iNaCoMM 2013](http://www.inacomm2013.ammindia.org/Papers/026-inacomm2013_submission_236.pdf) |
| What happens when a solenoid is too weak: four strikes a dot, and torn paper | [Low-cost braille printer, JART](https://jart.icat.unam.mx/index.php/jart/article/download/3036/1298) |
| A printer that strikes one dot at a time | [BrailleRAP](https://braillerap-en.readthedocs.io/en/latest/bom.html), [HackSpace article with its cost](https://www.raspberrypi.com/news/open-source-braille-embosser-hackspace-78/) |
| Earlier embossing wheels with a grooved anvil, where either one may move. No longer in force, by Google's listing | [WO2009065115A1](https://patents.google.com/patent/WO2009065115A1/en), [US20120304875A1](https://patents.google.com/patent/US20120304875A1/en) |
| A full-width die rail with a moving stamp | [DE2700536A1](https://patents.google.com/patent/DE2700536A1/en) (*summary*) |
| Pins in the first drawing, 1.5 × 19.5 mm. Not a stock size, and the page was gone on December 28 | [Simply Bearings](https://simplybearings.co.uk/shop/p100106/1.5x19.5mm-Rounded-End-Loose-Needle-Roller-/product_info.html) (*summary*) |
| Pins of a shorter length, 1.5 × 15.8 mm, $0.94 each for 1 to 49. NRA means rounded ends | [123Bearing](https://www.123bearing.com/accessories/balls-needles/needles/nra-1.50x15.80-ina) (*summary*) |
| Pins: needle rollers, NRA 1.5 × 19.8 mm, $2.07 each for 1 to 19, 12 in stock. Looked up December 28 | [123Bearing](https://www.123bearing.com/accessories/balls-needles/needles/nra-1.50x19.80) (*summary*) |
| NRA has rounded ends and NRB has flat ends | [Bearing Boys](https://www.bearingboys.co.uk/Loose-Needle-Rollers-870888-c) |
| How round a "rounded" end must be, and how much length may vary | [ISO 3096:1996, sample](https://cdn.standards.iteh.ai/samples/20526/79dcd9fc5d484828b2137ef6155f45eb/ISO-3096-1996.pdf) |
| Dowel pins, 1.5 × 20 mm, hardened. 2,581 in stock in the US on December 28. Price needs a login | [Metric & Multistandard](https://www.metricmcc.com/6325-hardened-steel-dowel-pin-15x20-p-18424.html) |
| The same dowel pins in a pack of 100. Price not seen | [Amazon](https://www.amazon.com/Dowel-Pin-Steel-1-5x20mm-PK100/dp/B01N9ZIWS0) (*summary*) |
| Shape of a dowel pin's end, and its length error. The table starts at 2 mm, so 1.5 mm is worked out from it | [Ganter DIN 6325](https://live-katalog.ganternorm.com/pdf/ganter/en/6325.pdf) |
| Die wire: music wire 0.039 in (1.0 mm) and 0.032 in (0.8 mm), 36 in long, four to a pack | [0.039 in at Zoro](https://zoro.com/k-s-precision-metals-4pk-039x36-music-wire-497/i/G108186115), [0.032 in at Zoro](https://zoro.com/k-s-precision-metals-4pk-032x36-music-wire-501/i/G508186203) (*summary*) |

### Version 3: the electronics box

Looked up on December 28, 2026. *Summary* means only a search result was read.

| Used for | Source |
| --- | --- |
| Stop button: contact ratings, size, panel thickness, and the lock that must be fitted | [IDEC HW series](https://mm.digikey.com/Volume0/opasdata/d220001/medias/docus/7559/EP5204AHWestop.pdf) |
| Info, Paper, and Go buttons: 16 mm, ratings, and size | [LAS1-A](https://elitaliaweb.it/images/uploads/ds-switches-pushbuttons/LAS1-A.pdf) |
| Relay with a mounting flange, 24 V coil, two contacts, rated to 55 °C | [Schneider 92S series](https://static.chipdip.ru/lib/682/DOC011682307.pdf) |
| A similar relay. Prices from about $9 to $46, and stock differs a lot between shops | [TE T92S7D22-24 at DigiKey](https://www.digikey.ca/en/products/detail/te-connectivity-potter-brumfield-relays/T92S7D22-24/254516) (*summary*) |
| Wi-Fi board: its size, and how its USB sockets feed the 5 V pin | [Drawing](https://dl.espressif.com/dl/PCB_ESP32-S3-DevKitC-1_V1_20210312CB.pdf), [circuit](https://dl.espressif.com/dl/schematics/SCH_ESP32-S3-DevKitC-1_V1.1_20221130.pdf) |
| Motor board: its size. The places of its holes aren't given | [FYSETC Spider](https://fysetc.github.io/Spider), [V3.0 at West3D](https://west3d.com/products/fysetc-spider-motherboard-32bit-controller-board) |
| Ground connector, five wires, 30 × 18.6 × 8.4 mm | [WAGO 221-415](https://cdn.automationdirect.com/static/specs/cutsheet/221-415_cutsheet.pdf) (*summary*) |
| A round USB-C panel socket. The drawing's size is a guess | [Adafruit 4218](https://www.adafruit.com/product/4218) (*summary*) |

### Version 3: the wiring, motor board, filament, motors, and sensors

Looked up on December 28, 2026. *Summary* means only a search result was read.

| Used for | Source |
| --- | --- |
| Spider V3.0: sockets, sensor supply, terminals, and the places of its holes, measured from the picture | [FYSETC's V3.0 page](https://docs.fysetc.com/en/article/spider-gjnpem/) |
| Spider V3.0 price, $39.99 | [West3D](https://west3d.com/products/fysetc-spider-motherboard-32bit-controller-board) |
| Other boards: size, chip, and price | [Octopus](https://global.bttwiki.com/Octopus.html), [Octopus Pro](https://biqu.equipment/products/bigtreetech-octopus-pro-v1-0-chip-f446), [SKR 3](https://biqu.equipment/collections/control-board/products/bigtreetech-btt-skr-3-control-board-for-3d-printer), [Manta M5P](https://global.bttwiki.com/M5P.html) |
| Hood switches: 4 A resistive and 3 A motor load at 30 V DC | [Omron SS data sheet](https://docs.rs-online.com/8670/0900766b80356235.pdf) |
| Heat switches: 10 A at 24 V DC, from one maker only | [KSD9700 data sheet](https://static.chipdip.ru/lib/634/DOC009634768.pdf) |
| 5 V fan, 40 × 40 × 10 mm, 0.05 A at most | [Noctua NF-A4x10 5V](https://noctua.at/en/products/fan/nf-a4x10-5v/specification) (*summary*) |
| SUNLU PLA+ 2.0: softens at 54 °C, 56 °C under light load | [SUNLU](https://sunlu.com/products/pla-plus-2-0-filament) |
| Kexcelled flame-retardant PLA: 60 °C, weak between layers, no flame test shown | [Data sheet](https://3ddruckboss.de/cdn/shop/files/TDS_Kexcelled_K6_PLA_FR.pdf) |
| The owned NEMA 17s, as listed: 59 mm, 2.1 A, 0.76 N·m, 2.8 mH, 5 mm D shaft. One page says 1.3 Ω and another 1.8 Ω. No page gives the shaft's length. The seller's drawing, from the project lead, does: 23 ± 0.5 mm. It also shows a 40 mm body, which the project lead confirmed, so the listing's strength is doubtful | [Amazon US](https://www.amazon.com/est%C3%A1ndar-107-62oz-impresora-industrial-1-66x1-66x2-33/dp/B0D227JC1R), [Amazon UK](https://www.amazon.co.uk/BESJMYT-Standard-107-62oz-Industrial-1-65x1-65x2-32inch/dp/B0D227JC1R) (*summary*) |
| 60 mm NEMA 17 for the press: 2.1 A, 0.65 N·m, 1.6 Ω. The $25 for two motors is an estimate from a sister model at $13.05 | [17HS24-2104S](https://www.oyostepper.com/goods-53-Nema-17-Stepper-Motor-Bipolar-18-deg-65Ncm-92ozin-21A-336V-42x42x60mm-4-Wires.html), [sister model](https://www.omc-stepperonline.com/dual-shaft-nema-17-bipolar-1-8deg-65ncm-92-3oz-in-2-10a-3-36v-42x42x60mm-4-wires-17hs24-2104d) (*summaries*) |
| Rail block MGN12H: four M3 holes, only 3.5 mm deep | [HIWIN catalog](https://damencnc.com/userdata/file/3455-3_HIWIN_MGN_and_MGW_Product_Catalog_2023.pdf) |
| Small NEMA 14: 26 mm, 0.4 A, 0.14 N·m, 30 Ω, 30 mH, 0.12 kg | [STEPPERONLINE](https://www.omc-stepperonline.com/hybrid-stepper-motor/nema-14-bipolar-18deg-14ncm-20ozin-04a-12v-35x35x26mm-4-wires-14hs10-0404s.html) (*summary*) |
| Weight of a 60 mm NEMA 17, about 0.5 kg. The model uses 0.48 | [STEPPERONLINE 17HS24-2104S](https://www.oyostepper.com/goods-53-Nema-17-Stepper-Motor-Bipolar-18-deg-65Ncm-92ozin-21A-336V-42x42x60mm-4-Wires.html) (*summary*) |
| Magnetic sensor: on by 200 gauss, off by 110, 3 to 24 V, works with a south pole | [Allegro A1120 family data sheet](https://datasheet.octopart.com/A1120LUA-T-Allegro-MicroSystems-LLC-datasheet-8821124.pdf) |
| Hood switch SS-5FL111-3T: 5 A at 30 V DC, 1 mm contact gap, two 2.8 mm push-on tabs, lever travel, and 10 A surge limit. The SS-10GL has no DC rating there | [Omron SS data sheet](https://omronfs.omron.com/en_US/ecb/products/pdf/en-ss.pdf) |
| Stop's screws: forks or ferrules, not rings, and two wires at most | [IDEC HW series](https://docs.rs-online.com/c29d/0900766b814844e9.pdf) |
| Wi-Fi board: power it by USB or by its 5 V pin, not both | [Espressif's DevKitC-1 guide](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitc-1/user_guide_v1.1.html) |
| Relay tabs, 6.35 × 0.81 mm | [TE T92 data sheet](https://assets.rs-online.com/v1698942990/Datasheets/a085555ce9ad07aab343bdb07c0a4b47.pdf) |
| Info, Paper, and Go: 2.8 × 0.5 mm tabs | [LAS1-A](https://elitaliaweb.it/images/uploads/ds-switches-pushbuttons/LAS1-A.pdf) |
| Interlock switch: 30 × 15 × 78 mm, contacts forced open, 2.3 A at 30 V DC. £60.85 before tax at one UK shop | [IDEC HS6B at RS](https://uk.rs-online.com/web/p/safety-interlock-switches/1794748) |
| Slot sensor's outside size and 3.1 mm gap | [Vishay TCST1103](https://www.vishay.com/en/product/83764) (*summary*) |
| Reflecting sensor's size and its best distance, 2.5 mm | [Vishay TCRT5000](https://www.vishay.com/en/product/83760/) (*summary*) |
