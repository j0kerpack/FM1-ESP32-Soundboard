# Log

One entry per round: what was built or flashed, what was seen. "Built" means built in the cloud session only;
"measured" means the user saw it on the hardware.

## 2026-12-21 — Experiment 1 (toolchain): built, not yet flashed

- ESP-IDF v6.1.1 installs in the cloud session (`install.sh esp32s3`). It needs `dl.espressif.com` for the Python
  constraints file; that host had to be allowed in the session's network settings. The rest comes from GitHub and
  PyPI.
- Project: target esp32s3, 16 MB flash, 8 MB octal PSRAM (boot continues if the PSRAM is not found), console on
  UART0 (the "USB-to-UART" port), 115200 baud.
- Built from commit 0a37af2: `idf.py build`, then `idf.py merge-bin -o fm1-soundboard-exp1.bin`. One merged image
  of 243376 bytes, to be written at address 0. The build's only warnings come from ESP-IDF's own components.
- Expected serial output after the boot loader's lines:

  ```
  I (...) fm1: fm1-soundboard 0a37af2, built Dec 21 2026 21:54:42, ESP-IDF v6.1.1
  I (...) fm1: chip: 2 cores, revision v0.x
  I (...) fm1: flash: 16 MB
  I (...) fm1: psram: 8 MB
  I (...) fm1: alive 0 s
  I (...) fm1: alive 1 s
  ```

- Not tested on hardware. Result: (to be filled in from the user's serial log)

## 2026-12-23 — Experiment 2 (I2S alone): built, not yet flashed

- DAC module, from the seller's description the user sent (not checked on the part): supply DC 5 V to 10 V on VCC;
  no master clock needed (the chip's PLL makes it from BCK); format I2S or left-justified by a manual switch; filter
  by the FLT port. The description warns that on one variant of the board the BCK and DATA markings are swapped.
- Wiring used by this build: BCK = GPIO 1, DATA = GPIO 42, LRCK = GPIO 41, GND, VCC to the board's 5V pin. A first
  build (commit 68b2424) used GPIO 5, 6, 7 as the brief proposed; it was never flashed. Those pins run to the camera
  connector, and the user prefers pins that go to nothing else on the board. On the user's module FLT is a solder
  jumper (L/N), not a header pin; the header has six pins: BCK, DATA, LRCK, GND, GND, VCC.
- The user reports that the right-hand USB-C socket (module at the top, sockets at the bottom) is the one normally
  used for flashing; to be confirmed by the first flash.
- Built from commit 94482e4 with ESP-IDF v6.1.1: merged image of 284224 bytes. 1 kHz sine, 44.1 kHz, 16-bit
  stereo, both channels, -20 dBFS (peak 3277 of 32767). The identity lines of experiment 1 are still printed, so
  this image also answers experiment 1.
- Expected serial output, the last line repeating every 5 s:

  ```
  I (...) fm1: fm1-soundboard 94482e4, built Dec 23 2026 16:45:11, ESP-IDF v6.1.1
  I (...) fm1: chip: 2 cores, revision v0.x
  I (...) fm1: flash: 16 MB
  I (...) fm1: psram: 8 MB
  I (...) fm1: i2s: 44100 Hz, 16-bit stereo, BCK=GPIO1 LRCK=GPIO41 DATA=GPIO42, no MCLK
  I (...) fm1: tone: 1000 Hz on both channels, peak 3277 of 32767 (-20 dBFS)
  I (...) fm1: i2s: 220500 frames total, 44100.0 frames/s, underruns 0, write errors 0
  ```

  The frames/s figure is counted against the ESP32's own timer, which runs from the same crystal as the I2S clock:
  it shows the rate the clock divider really gives, not the crystal's error.
- Not tested on hardware. Result: (to be filled in from the user's serial log and what was heard)
