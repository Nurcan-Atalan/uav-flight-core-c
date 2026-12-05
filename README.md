# UAV Flight Core (C)

Portable, embedded-style C code for the building blocks of a UAV flight controller.
Written without dynamic memory and with fixed-width types, so the same modules can later run on an STM32 microcontroller. Everything is developed and tested on a PC first, no hardware needed.

## Modules

| Module | Purpose |
| --- | --- |
| `ring_buffer` | Fixed-size byte FIFO with caller-provided storage (e.g. a UART receive buffer) |
| `crc16` | CRC-16/CCITT-FALSE checksum, bitwise (no lookup table) |
| `packet` | Binary frame `0xAA 0x55 LEN PAYLOAD CRC16`: encoder and a byte-by-byte decoder state machine that resynchronises after noise |
| `telemetry` | Compact 6-byte big-endian payload (altitude, battery, sequence), independent of struct padding and CPU endianness |
| `filter` | Moving average (fixed window) and first-order low-pass filter |
| `flight_fsm` | Flight mode state machine: IDLE, ARMED, TAKEOFF, CRUISE, LANDING, FAILSAFE with automatic failsafe on low battery or lost link |

## Flight state machine

```
IDLE --ARM--> ARMED --TAKEOFF--> TAKEOFF --altitude reached--> CRUISE
                                    |                             |
                                    +-- low battery / link lost --+--> FAILSAFE --touchdown--> IDLE
                                                                  |
                                              LAND command  ------+--> LANDING  --touchdown--> IDLE
```

- ARM is rejected when the battery is below 30 %
- Failsafe is triggered while airborne when the battery drops below 20 %, or the link is lost for 3 seconds
- Commands are ignored during failsafe

## Simulation

`app/simulate.c` connects every module into one chain:

```
simulated vehicle -> telemetry pack -> packet encode -> noisy link
   -> ring buffer -> packet decoder -> telemetry unpack
   -> sensor filters -> flight state machine
```

Three scenarios: `normal` (take off, cruise, land on command), `lowbattery` (battery drains until failsafe) and `linkloss` (radio link is cut for 15 s). 5 % of the frames are corrupted on purpose, and the CRC rejects every one of them.

Example output (`normal`):

```
  >> t=  1.0s  command ARM     accepted
  >> t=  3.0s  command TAKEOFF accepted
  >> t= 23.2s  TAKEOFF -> CRUISE
  >> t= 40.0s  command LAND    accepted
  >> t= 80.7s  LANDING -> IDLE
```

## Build and run (Windows)

Requires GCC (for example WinLibs). In PowerShell, from the project folder:

```
.\test.bat                      builds and runs the unit tests
.\simulate.bat normal           runs a scenario (normal | lowbattery | linkloss)
```

On Linux/macOS, or with `make` installed (`mingw32-make` on Windows): `make test` and `make simulate`.

The tests also pass with AddressSanitizer and UndefinedBehaviorSanitizer enabled and with `-Wconversion -Wshadow`.

## Project structure

```
include/   public headers
src/       portable modules (no dynamic memory, no OS dependencies)
app/       PC simulation
tests/     unit tests (small custom test framework, no dependencies)
```

## Roadmap

- [x] Ring buffer, CRC-16, packet framing with tests
- [x] Sensor filters (moving average, low-pass)
- [x] Flight state machine with failsafe
- [x] End-to-end simulation of the whole chain
- [ ] Send telemetry frames to the Python ground station
- [ ] Run the modules on a real STM32 board
