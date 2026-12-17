# Changelog

All notable changes to this project are documented here.
Format based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/).

## [Unreleased]

### Added (0.3.0)
- 64-bit float processing (double precision path), gain computed in double.
- Amber skin (knob and fader), selectable in the configuration (*Skin*), saved with the project.

### Changed (0.3.0)
- Gain value snapped to the exact 0.001 dB grid in double precision: 0.000 dB is now bit-transparent.
- Gain value shown with sign (e.g. +0.000 dB). Window base size 300×480.

### Added (0.2.0)
- Gain control in dB, 0.001 dB resolution, editable value, Shift+drag fine adjustment, double click resets to 0 dB.
- Configurable view (knob or fader) and range (default ±24 dB, 1–48 dB).
- Phase invert switch.
- 20 ms gain smoothing, linear in dB.
- Phase invert switches at the next zero crossing of each channel (no volume dip); 5 ms ramp as fallback after 50 ms.
- Resizable window (corner drag, uniform scaling 75–300 %), size saved with the project.

### Added (0.1.0)

### Added
- Project skeleton: CMake + JUCE 9, pass-through VST3 plug-in with build information in the window.
- GitHub Actions: format check, Windows and macOS builds, pluginval validation, single `nightly` pre-release.
- Install scripts for Windows and macOS, documentation.
