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
