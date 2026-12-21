# Instructions for Claude in this repository

## Language

Talk to the user in **German**. Write code, comments, commit messages and documents in English.

## What this project is

An experiment: an ESP32-S3 board acts as **USB host** for an M-VAVE FM-1 running the InfeKt-FM1 firmware, takes the
FM-1's USB audio stream and plays it through an external I2S DAC (PCM5102A). The goal is a better analog output than
the FM-1's own. Read `docs/brief.md` first: hardware, what is known about the FM-1's USB audio, the open questions
and the order of experiments.

## Rules

- This repository is **public**. Every push publishes. Push only when the user says so; the user decides what public
  texts say (README, names, licence).
- Nothing from the FM-1 firmware's private work repository belongs here: no firmware sources, no patches, no
  recordings, no measurement data from it. Facts about the FM-1's USB interface are in `docs/brief.md`; anything else
  is measured on the device (descriptors read by the ESP32) and written down here.
- Do not write about which instrument the FM-1 firmware reproduces; it does not matter for this project.
- Third-party code only with a licence that allows it, named with its source. Espressif's ESP-IDF and its components
  are fine.
- Report honestly: what was measured on hardware (with numbers), what was only built, what is untested. Nothing can
  be tested on hardware from the cloud session: the user flashes and reports, so give exact steps and say what output
  to send back (serial log lines).
- Small, well-described commits. Never force-push.

## How to work

1. Read `docs/brief.md`. Ask the user for anything marked "to confirm" before relying on it (wiring, jumpers, power).
2. One experiment at a time, in the brief's order; each ends with a serial log the user sends back and a short entry
   in `docs/log.md` (what was flashed, what was seen).
3. ESP-IDF (not Arduino; the user agreed); state the IDF version used. Hand over one merged .bin per round, as
   `docs/brief.md` ("How a round works") says; do not commit build outputs. Check Espressif's current
   documentation for the USB host and I2S APIs rather than relying on memory.
4. Audio first: no dropouts, stable clock. Features (MIDI, display, Wi-Fi) only after the audio path is proven.
