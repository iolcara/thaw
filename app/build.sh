#!/bin/bash
# Tests the app, then builds Thaw.app next to this file. Run: ./build.sh && open Thaw.app
set -e
cd "$(dirname "$0")"
parts="../calculators.cpp canvas.cpp scene.cpp app.cpp"
flags="-std=c++17 -O2 -Wall -Wextra -Wno-unused-parameter"

tests=$(mktemp -d)
trap 'rm -rf "$tests"' EXIT  # clean up, even if something fails
c++ $flags $parts test_app.cpp -o "$tests/thaw_test"
"$tests/thaw_test"

mkdir -p Thaw.app/Contents/MacOS Thaw.app/Contents/Resources
c++ $flags -fobjc-arc $parts main.mm -framework Cocoa -o Thaw.app/Contents/MacOS/Thaw
cp Info.plist Thaw.app/Contents/
cp Thaw.icns Thaw.app/Contents/Resources/
echo "Built Thaw.app"
