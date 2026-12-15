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

- VIN, 7 to 21 V, as on the Nano Every: U3 (TPS54202, 28 V maximum operating) makes +5V.
  R13/R14 start it at 6.4 V (6.9 V worst case) and stop it at 5.9 V. Every part on VIN is rated
  50 V (C14, C15, C16, R13) or more, and D7 (SMAJ22A) clamps the ringing of a hot-plugged supply
  on the ceramic input caps. VIN has no reverse-polarity protection, as on nano-328p.
- USB: VBUS through F1 (500 mA PTC) and D2 (Schottky) to +5V. The buck's 4.95 V sits above the
  USB path, so D2 is off when both are present.
- U4 (AP2112K-3.3) feeds the header's 3V3 pin from +5V.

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
