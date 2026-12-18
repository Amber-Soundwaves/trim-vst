# Changelog

All notable changes to this project are documented here.
Format based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), versions follow
[Semantic Versioning](https://semver.org/).

## [Unreleased]

## [1.0.0] - 2026-12-18

First stable release.

### Features
- Gain trim in dB with 0.001 dB resolution. The value can be typed; Shift + drag for fine adjustment, mouse wheel,
  double click resets to 0 dB.
- Configurable range of the control: ±24 dB by default, from ±1 to ±48 dB. The automation range in the host is
  fixed at ±48 dB.
- Phase (polarity) invert. Each channel switches at its next zero crossing: no click and no volume dip.
  A 5 ms ramp is used when no zero crossing arrives within 50 ms (DC, very low frequencies).
- Two views of the gain control: knob or fader.
- Two skins: Classic and Amber.
- Resizable window, from 75 % to 300 %, by dragging the bottom-right corner.
- All settings (gain, phase, view, range, skin, window size) are saved with the project.

### Audio
- Native 32-bit and 64-bit float processing (no conversion when the host runs at 64-bit precision).
- Gain computed in double precision on the exact 0.001 dB grid: 0.000 dB is bit-transparent.
- 20 ms gain smoothing, linear in dB. No latency, no tail. Mono and stereo.

### Platforms
- VST3 for Windows (x64) and macOS (universal: Apple Silicon and Intel), validated with pluginval
  (strictness level 5).
- Install scripts for Windows and macOS.

## Pre-releases (0.1.0 – 0.3.0)

Development versions, published only as the `nightly` pre-release:
- 0.1.0 – project skeleton, CI, install scripts, documentation.
- 0.2.0 – gain, range, view, phase invert, resizable window.
- 0.3.0 – 64-bit float processing, Amber skin, exact 0.001 dB grid.
