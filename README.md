# laser-link
Send text over a laser beam with Arduino and measure the bit error rate 
# Laser Link

A one-way laser communication link between two Arduino boards. The transmitter sends text by switching a laser on and off. The receiver reads the light with a photoresistor and turns it back into text.

I built this to learn the basics behind free-space optical communication: how data is turned into light pulses, how a receiver finds the start of each byte without a shared clock, and how alignment, ambient light and sensor speed affect errors.

![Receiver wiring from above](images/s.jpeg)
![Photoresistor and 10k resistor close-up](images/receiver_closeup.jpeg)
![Transmitter: UNO R3](images/transmitter.jpeg)

**Demo video:** [watch here](https://youtu.be/AONSxzF8Uuo)

## What it does

- Type any message on the transmitter and it appears on the receiver
- `demo` sends "Hello Observable Space!"
- `test` sends 50 known bytes, and the receiver reports the bit error rate
- `raw` (on the receiver) prints the light reading, used to calibrate the threshold

## Hardware

| Part | Role |
|---|---|
| Elegoo UNO R3 | Transmitter |
| KY-008 laser module | Light source, S pin to D8, `-` pin to GND |
| Arduino Nano R4 | Receiver |
| Photoresistor (LDR) + 10 kΩ resistor | Light sensor, wired as a voltage divider into A0 |
| Breadboard + jumper wires | |

### Receiver wiring

The photoresistor sits on the 5V side of the divider, so more light gives a higher reading on A0.

```
5V ── photoresistor ──┬── 10 kΩ ── GND
                      │
                      A0
```

Breadboard positions I used (Nano R4 straddling the center channel):

| Connection | Holes |
|---|---|
| 5V pin → red wire | j13 → i30 |
| A0 pin → green wire | j21 → i31 |
| GND pin → gray wire | a13 → j34 |
| Photoresistor | j30, j31 |
| 10 kΩ resistor | h31, h34 |

![Receiver wiring](images/receiver_wiring.jpg)

## How the protocol works

Each character is sent as a frame, similar to a UART:

| Part | Laser | Length |
|---|---|---|
| Start bit | ON | 1 bit |
| Data bits | ON = 1, OFF = 0 | 8 bits, least significant bit first |
| Stop bits | OFF | 2 bits |

The two boards do not share a clock. The receiver waits for the laser to turn on (the start bit), then samples each bit in the middle of its time slot. If the stop bit is not dark, the byte is marked as broken (`?`), and the receiver waits for the beam to stay dark before listening again, so one bad byte does not shift every byte after it.

The bit error rate test uses the same pseudo-random generator (xorshift, seed `0xACE1`) on both boards, so the receiver knows which bytes to expect.

## Settings

| Setting | Value | Why |
|---|---|---|
| `BIT_US` | 50000 (50 ms per bit, 20 bits/s) | Photoresistors react slowly, so faster speeds caused errors |
| `LIGHT_THRESHOLD` | 700 | Dark room reads about 100, laser on the sensor reads about 1000 |
| `LIGHT_MAKES_READING_LOWER` | false | Photoresistor is on the 5V side |

`BIT_US` must be the same on both boards.

## Results

| Speed | Bit error rate | Notes |
|---|---|---|
| 20 bits/s | RESULT | Lights off, paper tube around the sensor |

## Problems I ran into

- **The first receiver module never worked.** I started with a laser receiver module, but it always read the same value whether the laser hit it or not. I replaced it with a photoresistor and a 10 kΩ resistor, which also let me see the actual light level with `raw`.
- **Calibrating the threshold.** My first threshold (400) was below the room-light reading, so the receiver thought the laser was always on. Measuring dark, room light and laser readings and setting the threshold between them fixed it.
- **Ambient light and alignment.** Room light pushes the reading up and makes errors more likely. Turning the lights off, putting a paper tube around the sensor, and keeping both boards still helped the most.
- **Speed.** At 20 bits/s, long messages still sometimes get errors because the photoresistor is slow to go dark after a long run of ON bits.
- **Two boards, one computer.** I learned to check the board and port in each Arduino IDE window before uploading, after accidentally uploading the transmitter code to the receiver.

## Next steps

- Replace the photoresistor with a photodiode or phototransistor to go much faster
- Design and 3D print a mount that holds the laser and sensor in line
- Solder the receiver onto a perfboard so the wiring cannot come loose
- Add error detection (a checksum or parity bit) so the receiver can tell when a message is wrong

## Safety

The laser is only pointed at the sensor on the desk. Never point a laser at eyes, people, aircraft or the sky.

## Files

```
laser_link/    v1: single-board loopback test
transmitter/   v2 transmitter (UNO R3)
receiver/      v2 receiver (Nano R4, photoresistor)
images/        photos of the build
```