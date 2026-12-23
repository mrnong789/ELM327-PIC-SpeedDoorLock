# Toyota Vios 2012 Automatic Door Lock

Firmware for the PIC18F25K80 that reads vehicle speed from the CAN bus and
sends a door-lock command sequence once the speed reaches 20 km/h.

> This project transmits commands to a vehicle door-lock system. Test it only
> on a bench setup isolated from the vehicle, and have a qualified person
> verify compatibility with the target vehicle/ECU before use.

## How It Works

- Uses 500 kbps CAN with standard 11-bit identifiers.
- Passively receives the speed frame with ID `0x0B4`; it does not send OBD-II
  requests.
- Accepts frames with at least 8 data bytes and a valid checksum.
- Decodes speed in 0.01 km/h units using `((Byte5 << 8) | Byte6)`.
- When speed reaches `20.00 km/h`, sends a sequence of five frames on ID
  `0x750`, once per trip.
- Allows the sequence to be sent again after a speed frame with a value of
  zero is received.

## Hardware

- MCU: PIC18F25K80
- CAN transceiver/interface: modified ELM327 mini board used in the test setup
- MCU CAN TX/RX: RB2/RB3
- Internal oscillator: 16 MHz
- Programmer: PICkit 3

Check the actual board pinout and voltage levels before connecting anything.
The images show the hardware and wiring used in the test setup; they are not a
circuit schematic or a guarantee of pin compatibility.

### Test Setup

| Black ELM327 mini board | Green ELM327 mini board |
|---|---|
| ![Black ELM327 mini board](docs/images/can-board-front.jpg) | ![Green ELM327 mini board](docs/images/can-board-back.jpg) |

### Programmer Connection

![PICkit 3 and board setup](docs/images/programmer-setup.jpg)

![Example wiring](docs/images/programmer-wiring.jpg)

PICkit 3 programming pins: MCLR/VPP, VDD, VSS, PGD, and PGC. Check pin 1
orientation and the device pinout before connecting the programmer.

![PICkit 3 pinout](docs/images/pickit3-pinout.jpg)

## Build

Install MPLAB XC8 v4.00, MPLAB CMake Runner/CMake, Ninja, and
PIC18F-K_DFP version 1.17.312.

In VS Code, open the project and select the `doorlock_default_conf` CMake
configure preset in `cmake/doorlock/default/CMakePresets.json`, then run Build.
The firmware HEX file will be generated at:

```text
out/doorlock/default.hex
```

Alternatively, run these commands in PowerShell with CMake and Ninja available:

```powershell
Set-Location .\cmake\doorlock\default
cmake --preset doorlock_default_conf
cmake --build ..\..\..\_build\doorlock\default
```

## Programming the MCU

1. Open MPLAB IPE and select device `PIC18F25K80`.
2. Select programmer `PICkit 3`.
3. Load `out\doorlock\default.hex`.
4. Click **Write**, then **Verify**.

### PICkit 3 Programmer Application

The project includes the legacy PICkit 3 Programmer Application v3.10.00:
[Download PICkit 3 v3.zip](<docs/downloads/PICkit 3 v3.zip>).
This utility may change the PICkit 3 operating firmware and affect MPLAB
compatibility. Use it only if needed, and follow the included application guide.

## Testing and Safety

- Before connecting to an ECU, check the CAN bitrate, identifiers, checksum,
  CANH/CANL wiring, and termination with a CAN analyzer on a bench setup.
- Do not test this firmware on a moving vehicle or connect it to an
  unverified control system.
- Incorrect control frames may cause unexpected locking or unlocking behavior.
- The main source is `main.c`. Any changes to the threshold, CAN identifiers,
  or frame data must be reviewed and tested on a bench before use.
