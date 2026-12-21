#!/bin/bash
# Installs DropCrowd for FL Studio (VST3 + AU) and allows macOS to open it.
cd "$(dirname "$0")"
VST3_DIR="$HOME/Library/Audio/Plug-Ins/VST3"
AU_DIR="$HOME/Library/Audio/Plug-Ins/Components"
mkdir -p "$VST3_DIR" "$AU_DIR"
rm -rf "$VST3_DIR/DropCrowd.vst3" "$AU_DIR/DropCrowd.component"
cp -R DropCrowd.vst3 "$VST3_DIR/"
cp -R DropCrowd.component "$AU_DIR/"
# Remove the "downloaded from the internet" flag and re-sign on this Mac,
# so macOS Gatekeeper does not block the plugin inside FL Studio.
xattr -cr "$VST3_DIR/DropCrowd.vst3" "$AU_DIR/DropCrowd.component" 2>/dev/null
chmod -R u+rwX,go+rX "$VST3_DIR/DropCrowd.vst3" "$AU_DIR/DropCrowd.component"
chmod +x "$VST3_DIR/DropCrowd.vst3/Contents/MacOS/"* "$AU_DIR/DropCrowd.component/Contents/MacOS/"*
codesign --force --deep -s - "$VST3_DIR/DropCrowd.vst3" 2>/dev/null
codesign --force --deep -s - "$AU_DIR/DropCrowd.component" 2>/dev/null
# Also clean any copy put in the system-wide plug-in folders by hand
for P in "/Library/Audio/Plug-Ins/VST3/DropCrowd.vst3" "/Library/Audio/Plug-Ins/Components/DropCrowd.component"; do
  [ -e "$P" ] && echo "Found an old copy at $P (needs your password to fix)" && sudo xattr -cr "$P" && sudo codesign --force --deep -s - "$P"
done
killall -9 AudioComponentRegistrar 2>/dev/null
echo ""
echo "DropCrowd installed."
echo "Now open FL Studio -> Options -> Manage plugins -> Find more plugins."
echo "Then put DropCrowd on your Master mixer track."
echo ""
read -n 1 -s -r -p "Press any key to close."
