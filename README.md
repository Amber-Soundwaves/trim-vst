# Trim VST

A VST3 audio plug-in by **Amber Soundwaves** for Cubase (Windows and macOS), developed as a pilot project.

Trim is a utility gain plug-in: one gain control in dB with 0.001 dB resolution (knob or fader, configurable
range, default ±24 dB) and a phase invert switch. See [docs/requirements.md](docs/requirements.md).

## Download

**Stable release** (recommended):

| Platform | Download |
|---|---|
| Windows (x64) | [Trim-Windows.zip](https://github.com/amber-soundwaves/trim-vst/releases/latest/download/Trim-Windows.zip) |
| macOS (Apple Silicon + Intel) | [Trim-macOS.zip](https://github.com/amber-soundwaves/trim-vst/releases/latest/download/Trim-macOS.zip) |

All versions and release notes: [Releases](https://github.com/amber-soundwaves/trim-vst/releases).

**Nightly build**: every commit on `main` is built by GitHub Actions and published as the single
[nightly](https://github.com/amber-soundwaves/trim-vst/releases/tag/nightly) pre-release. Use it to test changes before the next release.

## Quick install

Close Cubase first.

**Windows** (PowerShell, a UAC prompt will appear):

```powershell
irm https://raw.githubusercontent.com/amber-soundwaves/trim-vst/main/scripts/install-windows.ps1 | iex
```

**macOS** (Terminal):

```bash
curl -sSL https://raw.githubusercontent.com/amber-soundwaves/trim-vst/main/scripts/install-macos.sh | bash
```

These commands install the latest stable release. For the nightly build, see [docs/installation.md](docs/installation.md).
Manual installation and troubleshooting: [docs/installation.md](docs/installation.md).

The plug-in window shows the version and the commit hash of the build, so you can check which build Cubase loaded.

## Documentation

- [docs/installation.md](docs/installation.md) – installing and updating the plug-in in Cubase
- [docs/development.md](docs/development.md) – project structure, build pipeline, local builds
- [docs/requirements.md](docs/requirements.md) – functional requirements
- [CHANGELOG.md](CHANGELOG.md) – changes between versions

## Technology

- C++20, [JUCE 9](https://juce.com) (used under the AGPLv3), CMake
- VST3 format (Steinberg VST 3 SDK, MIT licence, bundled with JUCE)
- CI: GitHub Actions, validation with [pluginval](https://github.com/Tracktion/pluginval)

## Licence

Copyright (c) 2026 Amber Soundwaves.

GNU Affero General Public License v3.0, see [LICENSE](LICENSE).
JUCE is used under the AGPLv3. VST is a registered trademark of Steinberg Media Technologies GmbH.
