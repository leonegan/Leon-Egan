#!/bin/bash
# Installs DropCrowd for FL Studio (VST3 + AU) and allows macOS to open it.
cd "$(dirname "$0")"
VST3_DIR="$HOME/Library/Audio/Plug-Ins/VST3"
AU_DIR="$HOME/Library/Audio/Plug-Ins/Components"
mkdir -p "$VST3_DIR" "$AU_DIR"
rm -rf "$VST3_DIR/DropCrowd.vst3" "$AU_DIR/DropCrowd.component"
cp -R DropCrowd.vst3 "$VST3_DIR/"
cp -R DropCrowd.component "$AU_DIR/"
xattr -dr com.apple.quarantine "$VST3_DIR/DropCrowd.vst3" "$AU_DIR/DropCrowd.component" 2>/dev/null
killall -9 AudioComponentRegistrar 2>/dev/null
echo ""
echo "DropCrowd installed."
echo "Now open FL Studio -> Options -> Manage plugins -> Find more plugins."
echo "Then put DropCrowd on your Master mixer track."
echo ""
read -n 1 -s -r -p "Press any key to close."
