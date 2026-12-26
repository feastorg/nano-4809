# nano-4809

A Nano-format ATmega4809 development board with the Arduino Nano Every's pin map:
ATmega4809-AU (TQFP-48), CH340X USB-UART on USB-C, TPS54202 buck from VIN. 43.18 × 17.78 mm,
four layers, parts on both sides.

**Board:** KiCad project in [`hardware/`](hardware/) · details in [`grain.yaml`](grain.yaml)

## Status

- Revision: r1, tagged at 89c69a9, not yet ordered. `just check` passes ERC and DRC (with
  schematic parity).
- Known issues and the remaining work: [open issues](https://github.com/feastorg/nano-4809/issues).

## Layout

- Four layers: F signals and a GND pour, In1 solid GND, In2 signals, B signals with a +5V pour
  and a GND pour under the buck. U1 sits at 45 degrees.
- The GND and +5V pours join SMD pads solid and through-hole pads (the J2 and J3 pins) through
  thermal reliefs, so the headers hand-solder.
- In2 also carries +5V: a pour east of x 30.6, and one strip from it under U1's north side,
  between the D6 lane and the D8, MOSI and MISO lanes. The strip joins the CH340X, the left-hand
  +5V area of B and U1 pin 42 with C7 to the buck's output.
- Buck (TI SLVSDG7A section 10): U3 and its input caps on B; L1 (3 mm tall) on F, so B stays
  under the headers' 2.5 mm insulator. SW goes from U3 pin 2 to L1 and to the boot cap C17 on
  In2; the output caps C18, C19 and C22 sit on B under and beside L1, tied to it by two vias
  and a B run.
- USB: D+ and D- run 1.5 to 1.9 mm apart from J1 to U5 and 0.35 mm apart from U5 to U2, 12.2
  and 12.8 mm of track. The CH340X is full speed (12 Mbit/s), where the pair's impedance does not
  matter, so the board needs no impedance control.

## Programming

- The CH340X (U2) bridges USB to USART3 on its alternate pins, PB4 (TX) and PB5 (RX), as on the
  Every. Uploads use an Optiboot bootloader on that port, set up in [Firmware](#firmware); the stock
  "Arduino Nano Every" board entry expects the Every's SAMD11 bridge and does not work.
- The TX and RX LEDs show the bridge's side of the link, as on nano-328p and Arduino's boards.
  D4 (red, TX) sits on MCU_RX and lights while the CH340X sends to the MCU; D3 (green, RX) sits
  on MCU_TX and lights while the MCU sends to the CH340X. D5 (yellow) is L on D13, D1 (green)
  is power.
- The bootloader goes on once, over UPDI, through the pads TP1 (UPDI, through R6 470R), TP2
  (+5V) and TP3 (GND). That step must also set the reset pin to RESET (fuse SYSCFG0
  RSTPINCFG): the factory value is GPIO.
  The command is under [Firmware](#firmware).
- The test pads are 1.0 mm round pads on F, by the reset circuit, in a triangle for pogo pins.
  Centres in mm from the board's top-left corner (the USB end, J2 along the top): TP1 (30.6,
  4.6), TP2 (31.6, 6.4), TP3 (32.6, 4.6).
- Auto-reset: the CH340X's pin 6 is DTR# when R5 joins it to pin 5 (WCH CH340DS1 V3C, 5.3).
  DTR# falling pulls RESET low through C10; D6 clamps the rising edge to +5V.
- JP1 picks the auto-reset source and ships bridged 1-2 (DTR#). Bench-check auto-reset on the
  first boards. If DTR# does not reset the board, cut the 1-2 trace and bridge 2-3, which takes
  RTS# (pin 4) instead.

## Firmware

[`firmware/`](firmware/) is a [PlatformIO](https://platformio.org/) project with a bring-up test
program. I have not run any of it on a board yet: neither the bootloader step, nor the upload, nor
the program.

```sh
pio run -d firmware
```

It uses [MegaCoreX](https://github.com/MCUdude/MegaCoreX) with its Nano Every pin numbering, and
Optiboot on USART3 at 115200 baud. `Serial` is the USB port, `Serial1` is D0 and D1. The MCU runs at
16 MHz from its internal oscillator.

### First upload: the bootloader, once per board

It takes a SerialUPDI adapter (avrdude's `serialupdi`) at 5 V and two wires, soldered to the pads by
the reset circuit. Power the board from its own USB-C port and leave the adapter's 5V open:

| Adapter | Board |
| --- | --- |
| UPDI | TP1 (UPDI) |
| GND | TP3 (GND) |

To power the board from the adapter instead, connect its 5V to TP2 (+5V) and leave the USB-C port
unplugged.

The adapter can be any of these:

- A ready-made SerialUPDI adapter.
- A plain 5 V USB-serial adapter. Its RX is the UPDI wire. Join its TX to that wire through a small
  Schottky diode such as a BAT54, band towards TX. Many adapters have 1 to 2.2 kΩ in their TX line; if
  yours has none, put 470 Ω in series with the diode. Without a diode, use a resistor that makes 4.7 kΩ
  in total with the adapter's own; [it is less
  reliable](https://github.com/SpenceKonde/AVR-Guidance/blob/master/UPDI/jtag2updi.md).
- A spare 5 V Arduino Uno or classic Nano as that USB-serial adapter. Wire its RESET to its GND, so its
  MCU stays off the serial lines; it needs no sketch. Its pin 1 (TX) is then the UPDI wire, and its
  pin 0 (RX) joins it through the diode, band towards pin 0, or through 3.9 kΩ. These boards have 1 kΩ in
  both lines already. I worked this out from their schematics and have not tried it.

The 470R that the UPDI line needs is on the board (R6), so add none at TP1. With both USB cables in there
are two serial ports, so name the adapter's, not the board's:

```sh
pio run -d firmware -e nano_4809_bootloader -t bootloader --upload-port /dev/ttyUSB0
```

This writes the fuses, then Optiboot. The ones that matter here: OSCCFG 0x01 (16 MHz), SYSCFG0 0xC9
(PF6 is RESET), BOOTEND 0x02 (512 bytes for Optiboot) and BODCFG 0x54 (brown-out at 2.6 V). The 4.3
V brown-out level would hold the ATmega4809 nearer its 4.5 V minimum for 16 MHz, but it trips
anywhere from 3.9 to 4.5 V (DS40002173C, 32.8), which +5V on USB power can reach. Optiboot blinks
PA7, which is not connected, so L stays dark during an upload.

### Normal upload

Over the board's own USB port; DTR# resets the board into Optiboot, which waits 1 s:

```sh
pio run -d firmware -t upload
pio device monitor -d firmware
```

The test program blinks L, prints a counter, scans I2C on A4/A5 (`i`) and drives one header pin at a
time (`D5 h`, `D5 l`, `x` to release), for checking the headers with a meter. It refuses RST and
AREF.

## Power

- VIN, 7 to 21 V, as on the Nano Every: U3 (TPS54202H, 4.5 to 28 V) makes +5V. R13/R14 and
  U3's internal 1 MΩ EN pull-down start it at 5.9 V (6.3 V worst case) and stop it at 5.4 V
  (TI SLVSDG7A eq. 1 and 2).
- Ratings on VIN: U3 28 V operating and 30 V absolute maximum; C14, C15, C16 and R13 50 V. D7
  (SMAJ22A, 22 V standoff) clamps the ringing of a hot-plugged supply on the ceramic input caps.
  It is not a surge protector: its 35.5 V clamp at 11.3 A is past U3's 30 V maximum.
- **Plugging in a live supply:** r1 is marked 7-21V, but above 18 V connect the supply first and
  switch it on afterwards. With about 1 m of cable, the ringing on the input caps peaks near 19 V
  from 12 V, just under 30 V from 18 V, and 30 to 34 V from 21 V (my estimate, not measured).
- VIN has no reverse-polarity protection, as on nano-328p. A reversed supply forward-biases D7
  and can destroy it.
- On USB power alone, U3's high-side body diode back-feeds about 4 V from +5V onto the VIN
  header pin. U3 stays off (EN starts it at 5.9 V), so this is harmless, and the genuine Nano
  Every does the same.
- USB: VBUS through F1 (500 mA PTC) and D2 (Schottky) to +5V. The buck's output (4.74 to
  5.16 V) and the USB path can both feed +5V at once, which is harmless: D2 keeps +5V out of
  VBUS.
- U4 (AP2112K-3.3) feeds the header's 3V3 pin from +5V.

## Bench bring-up

Check these on the first boards; both hold for the genuine Nano Every too:

- Auto-reset from the IDE (see JP1 above).
- +5V on USB power under load. It is VBUS less F1 and D2: about 4.4 V at VBUS 4.75 V and
  100 mA (0.08 V across F1 at its 0.8 Ω R1max, roughly 0.3 V across D2). The ATmega4809 needs
  4.5 V for clocks above 10 MHz (DS40002173C), and the board runs at 16 MHz.
- Inrush at USB attach. About 78 µF (nominal) sits behind VBUS: C5 and C6 on VUSB, and the +5V
  and 3.3 V caps through D2. USB 2.0 allows 10 µF at attach.

## Bill of materials

The schematic is the BOM. Each fitted part carries `Manufacturer`, `MPN` and `LCSC`: a JLC/LCSC
part number when JLC places it, or `hand` when it is soldered by hand (the two pin headers).
`just bom` writes `build/bom.csv`, one row per value, footprint and MPN.

- Order the bare board as a JLC standard 4-layer 1.6 mm board; it needs no impedance control.
- JLC parts sit on both sides, so the order is a two-sided Standard assembly.

## Before ordering

The pre-fab checklist and how to order from JLC are in bread-infra's
[jlc-ordering.md](https://github.com/feastorg/bread-infra/blob/main/docs/jlc-ordering.md#pre-fab-checklist).

- [x] Pre-fab checklist passed on commit 89c69a9, 2026-12-23, tagged `r1`

On the board files as merged by PR #16, 2026-12-17, with bread-infra v1.21.4. They supersede
d10530a's record (PR #12): pin labels, thermal reliefs, and via, track and silkscreen fixes.

1. Build and order sheet: passed on 89c69a9, 2026-12-17. Main's Docs Pipeline run
   [50221236132](https://github.com/feastorg/nano-4809/actions/runs/50221236132) passed every
   job, and its `nano-4809_JLC_order.md` reads `Ready to order`, stamp
   `github.com/feastorg/nano-4809 r1 89c69a9`: 4 layers, 1.6 mm, lead-free HASL, green and white,
   1 oz outer and inner, Standard assembly on both sides, 52 parts JLC places on 36 BOM lines.
2. BOM: passed. `validate_board.py --prefab`: all 54 fitted parts ready to order (52 JLC, 2 by
   hand). `jlc_align.py check`: 52 JLC parts, 35 C-numbers, 7 with a correction (U1 to U5 at 270
   degrees, U4 also 0.032 mm off, J1's origin 1.571 mm off, D2's 0.477 mm off), residual 0.24 mm
   or less. Check first in JLC's placement preview, as the order sheet says:
   - D1, D3, D5: JLC's pin-1 dot on the anode is expected, don't rotate. Their parts (KT-0805G
     C2297 green, KT-0805Y C2296 yellow) use JLC's `LED0805-R-RD` model, numbered the other way
     round from KiCad's footprint: a numbering difference, not a rotation error. D4, now the red
     NCD0805R1 (C84256, `LED0805-RD`), matches and needs no check.
   - D2: big body on big pad, pad 1, on +5V. Its symbol's pin-1 name is the other pad's.
   The hand list is J2 and J3, PRPC015SAAN-RC.
3. DRC and ERC: passed. All severities: 0 errors, 0 unconnected, 0 parity; ERC has none. DRC's
   12 warnings: 7 silk_edge_clearance (J1's, J2's and J3's silkscreen clipped at the board edge)
   and 5 lib_footprint_mismatch, D5, D7, U1, U3 and U4, whose silkscreen was edited on purpose
   (D5's bottom line, D7's edge line, the U1, U3 and U4 pin-1 triangles).
4. Case and outline: does not apply. A Grain has no case format.
5. Footprints: passed, as recorded for d10530a; PR #16 changed silkscreen only, no pads. Minor
   deviations, kept for r1: U2 (CH340X) pads 0.35 mm wide against EasyEDA's 0.28 (no WCH land
   pattern in hand); U3 and U4 on IPC SOT-23 pads; J1 as KiCad-Master-Lib's footprint (contact
   lands KiCad's, not HRO's); D7's D_SMA checked against EasyEDA; D6's SOD-323 pads
   0.6 x 0.45 mm against Hottech's 0.7 x 0.7; F1's pad gap 0.70 mm against Bourns' 1.00; D3, the
   LEDs and C5 at hand-solder sizes; the passives at KiCad's IPC sizes.
6. Silkscreen: passed on the board files of PR #16. Every header pin carries its Nano name on
   F (A1 and A2 on B, above J3); the test pads read `UPDI`, `+5V` and `GND` beside TP1, TP2 and
   TP3; every diode's bracket is on its cathode, pad 1 (D1 to D7, D2 on B); C5's + mark is on
   pad 1; U1 to U5 carry their pin-1 triangles; JP1's `1` and `3` are over DTR and RTS; the
   source-stamp path run is on B under J3.
7. Open issues: passed. #4: every JLC part was in stock on 2026-12-23, the lowest the ATmega4809
   (C1340041) at 407; check again when ordering. #7 (board entry and bootloader) does not affect
   the order.
8. Renders: signed off on 2026-12-23, on main's build of 89c69a9:
   - [board top](https://feastorg.github.io/nano-4809/renders/board_top.png)
   - [board bottom](https://feastorg.github.io/nano-4809/renders/board_bottom.png)
   - [JLC panel top](https://feastorg.github.io/nano-4809/kibot/nano-4809_JLC_panel_top.png)
   - [JLC panel bottom](https://feastorg.github.io/nano-4809/kibot/nano-4809_JLC_panel_bottom.png)

## Development

`just check` runs ERC and DRC (with schematic parity) on the board with kicad-cli and fails on any
error; it is the quick local gate. `hardware/Makefile` is bread-infra's KiBot build, which CI
runs: `make -C hardware erc`, `drc`, `sch_fab` and `pcb_fab` need KiBot and, for `pcb_fab`, a
bread-infra clone (`INFRA=`). On every pull request the Docs Pipeline runs bread-infra's manifest
and board validators, KiBot's ERC, DRC and fabrication outputs, and the `ok` gate over them.

## References

- [Designing Arduino Nano Hardware](https://docs.arduino.cc/learn/hardware/nano-pcb-guide/)
- Arduino Nano Every datasheet and schematic (ABX00028): [`docs/datasheets/`](docs/datasheets/)
- Candidate parts and related designs: [`docs/future-work.md`](docs/future-work.md)

## License

Hardware under CERN-OHL-S-2.0, software under GPL-3.0-or-later: see [LICENSING.md](LICENSING.md).
