# nano-4809

A Nano-format ATmega4809 development board with the Arduino Nano Every's pin map:
ATmega4809-AU (TQFP-48), CH340X USB-UART on USB-C, TPS54202 buck from VIN.

**In design.** The schematic in [`hardware/`](hardware/) is the 4809 circuit; the board is still
nano-328p's layout and is laid out again in
[#3](https://github.com/feastorg/nano-4809/issues/3). Until then `just check` passes ERC and
fails DRC on schematic parity. The remaining work is in the
[open issues](https://github.com/feastorg/nano-4809/issues).

**Board:** KiCad project in [`hardware/`](hardware/) · details in [`grain.yaml`](grain.yaml)

## Programming

- The CH340X (U2) bridges USB to USART3 on its alternate pins, PB4 (TX) and PB5 (RX), as on the
  Every. Uploads use an Optiboot bootloader on that port through MegaCoreX with the Nano Every
  pin numbering; the stock "Arduino Nano Every" board entry expects the Every's SAMD11 bridge
  and does not work.
- The bootloader goes on once, over UPDI, through the pads TP1 (UPDI, through R6 470R), TP2
  (+5V) and TP3 (GND). That step must also set the reset pin to RESET (fuse SYSCFG0
  RSTPINCFG): the factory value is GPIO.
- Auto-reset: the CH340X's pin 6 is DTR# when R5 joins it to pin 5 (WCH CH340DS1 V3C, 5.3).
  DTR# falling pulls RESET low through C10; D6 clamps the rising edge to +5V.
- JP1 picks the auto-reset source and ships bridged 1-2 (DTR#). Bench-check auto-reset on the
  first boards. If DTR# does not reset the board, cut the 1-2 trace and bridge 2-3, which takes
  RTS# (pin 4) instead.

## Power

- VIN, 7 to 21 V, as on the Nano Every: U3 (TPS54202H, 4.5 to 28 V) makes +5V. R13/R14 and
  U3's internal 1 MΩ EN pull-down start it at 5.9 V (6.3 V worst case) and stop it at 5.4 V
  (TI SLVSDG7A eq. 1 and 2).
- Ratings on VIN: U3 28 V operating and 30 V absolute maximum; C14, C15, C16 and R13 50 V. D7
  (SMAJ22A, 22 V standoff) clamps the ringing of a hot-plugged supply on the ceramic input caps.
  It is not a surge protector: its 35.5 V clamp at 11.3 A is past U3's 30 V maximum. VIN has no
  reverse-polarity protection, as on nano-328p.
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

## Development

`just check` runs ERC and DRC (with schematic parity) on the board and fails on any error.

## References

- [Designing Arduino Nano Hardware](https://docs.arduino.cc/learn/hardware/nano-pcb-guide/)
- Arduino Nano Every datasheet and schematic (ABX00028): [`docs/datasheets/`](docs/datasheets/)
- Candidate parts and related designs: [`docs/future-work.md`](docs/future-work.md)

## License

Hardware under CERN-OHL-S-2.0, software under GPL-3.0-or-later: see [LICENSING.md](LICENSING.md).
