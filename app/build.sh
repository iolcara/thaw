#!/bin/bash
# Tests the app, then builds Thaw.app next to this file. Run: ./build.sh && open Thaw.app
set -e
cd "$(dirname "$0")"
parts="../calculators.cpp canvas.cpp scene.cpp app.cpp"
flags="-std=c++17 -O2 -Wall -Wextra -Wno-unused-parameter"

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT  # clean up, even if something fails
c++ $flags $parts test_app.cpp -o "$work/thaw_test"
"$work/thaw_test"

# Build it out of sight, so a failed build never leaves half an app behind
new="$work/Thaw.app/Contents"
mkdir -p "$new/MacOS" "$new/Resources"
c++ $flags -fobjc-arc $parts main.mm -framework Cocoa -o "$new/MacOS/Thaw"
cp Info.plist "$new/"
cp Thaw.icns "$new/Resources/"
rm -rf Thaw.app
mv "$work/Thaw.app" .
echo "Built Thaw.app"
