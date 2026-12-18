# Development

## Workflow

```
edit code ─► commit + push to main ─► GitHub Actions ─► nightly pre-release ─► install ─► test in Cubase
```

No compiler is needed on the test machine: all builds run on GitHub.

## Project structure

```
trim-vst/
├── CMakeLists.txt              # build definition (JUCE fetched at configure time)
├── src/
│   ├── PluginProcessor.h/.cpp  # audio processing, parameters, state
│   ├── PluginEditor.h/.cpp     # plug-in window (panel, layouts per skin, resizing)
│   └── AmberLookAndFeel.h/.cpp # drawing of the Amber skin
├── scripts/
│   ├── install-windows.ps1     # download + install nightly on Windows
│   └── install-macos.sh        # download + install nightly on macOS
├── docs/                       # documentation
├── .github/workflows/ci.yml    # CI: check, build, validate, nightly release
├── .clang-format               # code style (enforced by CI)
├── CHANGELOG.md
└── LICENSE                     # AGPLv3
```

### Architecture

A VST3 plug-in has two sides:

- **Processor** (`PluginProcessor`): runs on the real-time audio thread. `processBlock()` receives a buffer of
  samples and modifies it in place. No memory allocation, locks, file or network I/O in this function.
- **Editor** (`PluginEditor`): the window, on the message (GUI) thread. It reads and writes parameters, never
  the audio directly.

Parameters are declared in `TrimAudioProcessor::createParameterLayout()` and managed by an
`AudioProcessorValueTreeState`. They are automatable in Cubase and saved in the project
(`getStateInformation` / `setStateInformation`).

Plug-in identity (in `CMakeLists.txt`): manufacturer code `Ambr`, plug-in code `Trm1`. **Do not change these
codes**: Cubase identifies the plug-in by them, and existing projects would no longer find it.

## Continuous integration

`.github/workflows/ci.yml` runs on every push and pull request:

| Job | Runner | What it does |
|---|---|---|
| `check` | Ubuntu | `clang-format` check of `src/` (pinned version, see `CLANG_FORMAT_VERSION`) |
| `build` | Windows, macOS | CMake build (Release), ad-hoc signing on macOS, validation with pluginval (strictness 5), zip |
| `nightly` | Ubuntu | push on `main` only: deletes the previous `nightly` pre-release and tag, creates a new one with both zips |
| `release` | Ubuntu | tag `vX.Y.Z` only: publishes the stable GitHub Release (see below) |

There is always exactly one pre-release, named `nightly`, pointing to the latest successful commit on `main`.
If the build or the validation fails, the previous nightly stays in place.

Build artefacts of every run (also pull requests) are kept for 14 days in the *Actions* tab.

## Versioning and releases

- Versions follow [Semantic Versioning](https://semver.org/): `MAJOR.MINOR.PATCH`. The version is set in
  `project(TrimVST VERSION x.y.z)` in `CMakeLists.txt`.
- The build commit (`TRIM_GIT_SHA`) and date are compiled in and shown in the plug-in window.
- **Compatibility rule:** never change the plug-in codes (`Ambr`, `Trm1`), the parameter IDs (`gain`, `invert`)
  or the ±48 dB parameter range in a 1.x version: existing Cubase projects depend on them.

### Making a release

1. Update `CHANGELOG.md`: move the items from `[Unreleased]` to a new `## [X.Y.Z] - YYYY-MM-DD` section.
2. Set the same version in `CMakeLists.txt`.
3. Commit and push to `main`, and wait for the CI to pass (the nightly is updated).
4. Tag and push the tag:
   ```bash
   git tag -a vX.Y.Z -m "Trim vX.Y.Z"
   git push origin vX.Y.Z
   ```
5. The CI checks that the tag matches the version and that `CHANGELOG.md` has a section for it, builds and
   validates both platforms, and publishes the GitHub Release with `Trim-Windows.zip`, `Trim-macOS.zip`,
   `SHA256SUMS.txt` and the CHANGELOG section as release notes. The release is marked as *latest*, so the
   `releases/latest/download/...` links and the install scripts point to it.

If the tag is wrong, delete it (`git push origin :refs/tags/vX.Y.Z`, `git tag -d vX.Y.Z`), fix, and tag again.

## Code style

Format before committing (same version as CI):

```bash
pip install clang-format==19.1.7
find src -name '*.h' -o -name '*.cpp' | xargs clang-format -i
```

## Local build (optional)

Requirements: CMake ≥ 3.22, Git, and a C++20 compiler (Visual Studio 2022 on Windows, Xcode on macOS).

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
```

Output: `build/Trim_artefacts/Release/VST3/Trim.vst3`. Linux builds also work (useful for compile checks), with
the JUCE system dependencies installed (ALSA, X11, FreeType, fontconfig development packages).

To avoid downloading JUCE at each clean build: `-DFETCHCONTENT_SOURCE_DIR_JUCE=/path/to/JUCE`.
