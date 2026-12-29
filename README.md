# Thaw

Two calculators from 2019, thawed out and rebuilt in C++ as a small pixel-art Mac app.

- **Temperature:** Fahrenheit to Celsius. Below freezing, the ship is stuck in ice. Warm it up and the ice breaks.
- **Quadratic:** solves ax² + bx + c = 0 and draws the curve over the sea. The answers are where it meets the water.

About ten seconds after your last key or click, the picture settles and Thaw stops drawing to save power. It also stops while its window is minimized, hidden or fully covered. If your Mac is set to **Reduce motion** when you open it, the picture holds still from the start.

![The Quadratic screen, with a curve crossing the water at 1 and 2](screenshot.png)

## Build the Mac app

You need Apple's command line tools (`xcode-select --install`). Nothing else to download. Tested on an M2 Mac with macOS 27.3.1.

    cd app
    ./build.sh && open Thaw.app

## Or run it in a terminal (Mac or Linux)

    c++ -std=c++17 calculators.cpp test.cpp -o test && ./test
    c++ -std=c++17 calculators.cpp main.cpp -o thaw && ./thaw

## How it's laid out

| File | Job |
|---|---|
| `calculators.cpp` | The math. It never prints or asks for anything. |
| `test.cpp` | Checks the math |
| `main.cpp` | The terminal version |
| `app/canvas.cpp` | Pixels and letters |
| `app/scene.cpp` | The ship, mountain, sea and curve |
| `app/app.cpp` | Typing, clicking and what to say |
| `app/main.mm` | The Mac window |
| `app/test_app.cpp` | Checks the app without opening a window |

## Privacy

Thaw runs only on your computer. It has no internet code, saves nothing you type, and quits when you close its window. macOS may keep a small graphics cache for it, as it does for other apps.

## Limits

- The app rounds Celsius to the nearest whole degree. The terminal version doesn't.
- Quadratic answers show six digits.
- If two answers agree to about seven digits or more, they may count as one.
- With very long numbers (around 8 digits), an equation that just misses having an answer may show one.
- Freezing and boiling are for plain water at sea level.
- Each box holds 8 characters, with no copy and paste.
- Switching calculators needs a mouse, and VoiceOver can't read the screen.

Built with help from Claude. MIT license.
