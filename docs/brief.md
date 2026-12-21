# Brief: FM-1 audio through an ESP32-S3 and a PCM5102A

Written 2026-12-21 as the hand-over from the FM-1 firmware project. Nothing in here has been built or tested on this
hardware. "Known" means known from the FM-1 firmware side; "to confirm" means check on the parts before relying on it.

## Goal

FM-1 (USB-C) → cable → ESP32-S3 (USB host) → I2S → PCM5102A module → line / headphone out.
First result wanted: the FM-1's sound from the DAC without clicks, with low and stable delay.

## Hardware

**ESP32-S3 board**: a development board with an ESP32-S3-WROOM N16R8 module (16 MB flash, 8 MB octal PSRAM), a
camera connector, a micro-SD slot on the back and two USB-C ports:

- "USB-to-UART" (CH343P): flashing and the serial log.
- "ESP32-S3 USB" / "USB-OTG": the chip's own USB (GPIO 19 = D−, GPIO 20 = D+). Only this port can be the host.

Pins taken on this board (from the seller's pin map, to confirm): PSRAM 35, 36, 37; SD card 38, 39, 40; RGB LED
(WS2812) 48; boot button 0; strapping 3, 45, 46; UART 43, 44; LED 2; USB 19, 20. The camera pins (4–18) are free
when no camera is fitted.

**DAC**: a PCM5102A module ("PCM5102MK 2.0") with RCA and 3.5 mm outputs. Header: FLT, BCK, DATA, LRCK, GND, GND,
VCC. Jumpers on the board for the format (I2S) and the filter.

Proposed wiring (to confirm with the user; any free pins do):

| PCM5102A module | ESP32-S3 board |
| --- | --- |
| BCK | GPIO 5 |
| LRCK | GPIO 6 |
| DATA | GPIO 7 |
| GND | GND |
| VCC | 5V (to confirm: the module has its own regulators; check its marking for 3.3 V or 5 V) |
| FLT | leave as the jumper sets it |

To confirm on the DAC module: that it needs no master clock (on these modules the SCK input is normally tied to
ground and the chip makes its clock from BCK), and that the format jumper is set to I2S.

Hints from other builders (community reports, not checked here): solder every header pin of the DAC module; the
PCM5102's XSMT pin must be high or the output stays muted (many modules do this with a solder bridge on the back);
SCK must be tied to ground.

## What is known about the FM-1's USB audio (InfeKt-FM1 firmware)

- USB full speed, a composite device: USB MIDI and USB audio (UAC1) on one cable.
- Audio out of the FM-1 (an IN endpoint for the host): 16-bit, stereo, 44.1 kHz only, asynchronous, 44 or 45 frames
  per 1 ms packet. The FM-1's own clock sets the pace.
- The FM-1 attaches as a device without bus power: two FM-1s connected by USB worked with one as host although
  neither supplied 5 V. So the ESP32 board probably does not have to supply 5 V to the FM-1 (to confirm).
- The FM-1 renders audio in blocks of 128 frames (2.9 ms); its own output delay setting does not matter here.
- Read everything else from the device: the first experiment with USB prints the FM-1's descriptors.

Community reports (not checked here, partly contradicting the above):

- A builder with another microcontroller as host: the FM-1 enumerates fine and shows an audio streaming interface
  next to the MIDI one; in that build **the host had to supply the 5 V**. This contradicts the two-FM-1 observation
  above, so plan for 5 V on the host port and test without it.
- A builder with an ESP32-S3 as host for other USB devices: the host port needs power, which on a similar board
  (YD-ESP32-S3) means bridging the "USB-OTG" pads near that port; the ESP32-S3 has few USB host channels, so do not
  open more endpoints than needed; a poor USB hub caused crackling, so connect the FM-1 directly.

## Open questions

1. **Host port power and wiring.** Does the board's USB-OTG port work as a host with a C-to-C cable to the FM-1?
   Many such boards have a solder bridge on the back ("USB-OTG") that puts 5 V on that port; to confirm on the
   board. Does Espressif's host stack need VBUS sensing configured or switched off?
2. **Espressif's USB audio host driver.** Is there a UAC1 host driver that takes an IN (recording) stream from a
   composite device, or must the audio interface be claimed by hand with the plain USB host library (isochronous IN
   transfers)? Check the current ESP-IDF / esp-usb documentation.
3. **Two clocks.** The FM-1's 44.1 kHz and the ESP32's I2S 44.1 kHz differ by some ten or hundred parts per
   million. Without correction the buffer runs empty or full every few seconds to minutes: a click. Options, to be
   measured: steering the I2S clock in fine steps by the buffer's fill (the ESP32-S3 is believed to have no audio
   PLL, so check what resolution its I2S clock divider gives), or a small resampler in software steered by the
   fill. Measure the real difference first.
4. **Delay.** USB packets of 1 ms plus the buffer needed for clock matching plus the I2S buffer: aim for a few
   milliseconds, measure what is reached.
5. **Power and noise.** USB power from a computer or charger into the ESP32 board and the DAC: check hum and noise
   on the DAC output, with the FM-1 on battery and while it charges.

## How a round works

The cloud session builds the firmware with ESP-IDF and hands over **one merged .bin file** (boot loader, partition
table and application in one, to be written at address 0). The user flashes it in the browser with Espressif's web
flasher (Chrome or Edge) over the "USB-to-UART" port, reads the serial log there (115200 baud) and sends the log
back. Each build prints a line with its name and build time first, so a log can be matched to a build. Whether the
ESP-IDF toolchain installs in the cloud session has not been tried; if a download host is blocked, say which.

## Order of experiments

1. Toolchain: ESP-IDF project builds, flashes over the UART port, a log line appears.
2. I2S alone: a 1 kHz sine at 44.1 kHz, 16-bit stereo from the PCM5102A. Confirms wiring, jumpers and supply.
3. USB host alone: the FM-1 enumerates; print its device, configuration, interface and endpoint descriptors.
4. Audio stream: open the FM-1's audio interface, receive the isochronous packets, count frames per second over a
   minute (the FM-1's rate against the ESP32's clock), no playback yet.
5. Playback: a ring buffer between USB and I2S, no clock matching; log the fill once a second and see how fast it
   drifts.
6. Clock matching by the fill; then a long run (30 min) with the fill and any underrun or overrun logged.
7. Measure the delay. Only then: MIDI over the same cable, a level control, anything else.

## Later ideas (not part of the first result)

- 24-bit audio from the FM-1 (needs a change in the FM-1 firmware).
- MIDI passed on by the ESP32 (DIN, Bluetooth or Wi-Fi).
- The ESP32 as more than an output: effects, a second DAC.
