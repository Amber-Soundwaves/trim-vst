# Installation

The plug-in is distributed as a `Trim.vst3` bundle inside a zip file, on the GitHub
[Releases](https://github.com/amber-soundwaves/trim-vst/releases) page:

- **Stable release** – the latest version tagged `vX.Y.Z`. This is what the scripts install by default.
- **Nightly build** – the `nightly` pre-release, replaced at every commit on `main`. For testing.

**Always close Cubase before installing or updating.** On Windows the plug-in file is locked while Cubase is
running, and Cubase does not reload a plug-in that is already loaded.

## Windows

Install location: `C:\Program Files\Common Files\VST3\Trim.vst3` (this is the standard VST3 folder, scanned by
Cubase). Writing there requires administrator rights.

### With the script

In PowerShell:

```powershell
irm https://raw.githubusercontent.com/amber-soundwaves/trim-vst/main/scripts/install-windows.ps1 | iex
```

or, from a clone of the repository:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\install-windows.ps1
# from a zip already downloaded:
powershell -ExecutionPolicy Bypass -File scripts\install-windows.ps1 -ZipPath C:\path\to\Trim-Windows.zip
```

Nightly build instead of the stable release:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\install-windows.ps1 -Nightly
# or, without a clone:
& ([scriptblock]::Create((irm https://raw.githubusercontent.com/amber-soundwaves/trim-vst/main/scripts/install-windows.ps1))) -Nightly
```

The script downloads the zip, unblocks it, and copies the plug-in (UAC prompt). No other software is needed:
the plug-in is built with the C++ runtime linked statically.

### Manually

1. Download `Trim-Windows.zip` from the
   [latest release](https://github.com/amber-soundwaves/trim-vst/releases/latest) (or from the nightly pre-release).
2. Right click on the zip > *Properties* > tick *Unblock* > *OK*.
3. Extract it: you get a folder `Trim.vst3`.
4. Copy `Trim.vst3` into `C:\Program Files\Common Files\VST3\` (replace the old one, if present).

## macOS

Install location: `~/Library/Audio/Plug-Ins/VST3/Trim.vst3` (user folder, no administrator rights needed).
`/Library/Audio/Plug-Ins/VST3/` also works, for all users.

### With the script

```bash
curl -sSL https://raw.githubusercontent.com/amber-soundwaves/trim-vst/main/scripts/install-macos.sh | bash
```

or, from a clone: `bash scripts/install-macos.sh [path/to/Trim-macOS.zip]`.

Nightly build: add `--nightly` (`... | bash -s -- --nightly` with the one-line command).

### Manually

1. Download `Trim-macOS.zip` from the [latest release](https://github.com/amber-soundwaves/trim-vst/releases/latest) and extract it.
2. Copy `Trim.vst3` into `~/Library/Audio/Plug-Ins/VST3/`.
3. Remove the quarantine flag set by the browser:
   ```bash
   xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/Trim.vst3
   ```

The build is signed ad-hoc, not notarised by Apple. This is fine for local use once the quarantine flag is removed.

## In Cubase

1. Start Cubase.
2. First installation: open *Studio > VST Plug-in Manager*. If Trim is not listed, use the rescan option, or
   check the *Blocklist* section: a plug-in that failed to load is moved there and can be reactivated.
3. Insert Trim on an audio track: it is in the vendor folder *Amber Soundwaves*, category *Fx / Tools*.
4. Open the plug-in window and check the build hash at the bottom: together with the version, it tells you
   exactly which build is loaded.

## Troubleshooting

| Problem | Check |
|---|---|
| Plug-in not listed | Is `Trim.vst3` in the right folder? Rescan in the Plug-in Manager; look in the Blocklist. |
| Old version still loaded | Cubase was open during the update: close it completely and restart. Compare the build hash. |
| Windows: copy fails | Cubase (or another host) is still running and holds the file. |
| macOS: "cannot be opened" / damaged | Remove the quarantine flag (see above). |
