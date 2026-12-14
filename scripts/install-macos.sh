#!/usr/bin/env bash
# Installs the latest nightly build of the Trim VST3 plug-in on macOS.
#
# Downloads Trim-macOS.zip from the "nightly" pre-release on GitHub (or uses a
# local zip passed as first argument), copies Trim.vst3 into
# ~/Library/Audio/Plug-Ins/VST3 and removes the quarantine flag.
#
# Usage:
#   bash scripts/install-macos.sh            # download latest nightly
#   bash scripts/install-macos.sh Trim-macOS.zip
#   curl -sSL https://raw.githubusercontent.com/amber-soundwaves/trim-vst/main/scripts/install-macos.sh | bash
set -euo pipefail

REPO="${TRIM_REPO:-amber-soundwaves/trim-vst}"
PLUGIN_NAME="Trim"
DEST="$HOME/Library/Audio/Plug-Ins/VST3"

if pgrep -fi "Cubase" > /dev/null; then
  echo "Cubase is running. Close it and run this script again." >&2
  exit 1
fi

WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT

ZIP="${1:-}"
if [ -z "$ZIP" ]; then
  URL="https://github.com/${REPO}/releases/download/nightly/${PLUGIN_NAME}-macOS.zip"
  ZIP="$WORK/${PLUGIN_NAME}-macOS.zip"
  echo "Downloading $URL"
  curl -fsSL -o "$ZIP" "$URL"
fi

ditto -x -k "$ZIP" "$WORK"
[ -d "$WORK/${PLUGIN_NAME}.vst3" ] || { echo "${PLUGIN_NAME}.vst3 not found in the archive." >&2; exit 1; }

mkdir -p "$DEST"
rm -rf "$DEST/${PLUGIN_NAME}.vst3"
ditto "$WORK/${PLUGIN_NAME}.vst3" "$DEST/${PLUGIN_NAME}.vst3"
xattr -dr com.apple.quarantine "$DEST/${PLUGIN_NAME}.vst3" 2>/dev/null || true

echo "Installed: $DEST/${PLUGIN_NAME}.vst3"
echo "Start Cubase. First time: Studio > VST Plug-in Manager, rescan if needed."
