#!/usr/bin/env bash
# Installs the Trim VST3 plug-in on macOS (latest stable release, or nightly build).
#
# Downloads Trim-macOS.zip from the latest stable release on GitHub (or from the
# "nightly" pre-release with --nightly, or uses a local zip passed as argument),
# copies Trim.vst3 into
# ~/Library/Audio/Plug-Ins/VST3 and removes the quarantine flag.
#
# Usage:
#   bash scripts/install-macos.sh                 # latest stable release
#   bash scripts/install-macos.sh --nightly       # latest nightly build
#   bash scripts/install-macos.sh Trim-macOS.zip  # local zip
#   curl -sSL https://raw.githubusercontent.com/amber-soundwaves/trim-vst/main/scripts/install-macos.sh | bash
#   curl -sSL https://raw.githubusercontent.com/amber-soundwaves/trim-vst/main/scripts/install-macos.sh | bash -s -- --nightly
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

ZIP=""
NIGHTLY=0
for arg in "$@"; do
  case "$arg" in
    --nightly) NIGHTLY=1 ;;
    *) ZIP="$arg" ;;
  esac
done

if [ -z "$ZIP" ]; then
  if [ "$NIGHTLY" = 1 ]; then
    URL="https://github.com/${REPO}/releases/download/nightly/${PLUGIN_NAME}-macOS.zip"
  else
    URL="https://github.com/${REPO}/releases/latest/download/${PLUGIN_NAME}-macOS.zip"
  fi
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
