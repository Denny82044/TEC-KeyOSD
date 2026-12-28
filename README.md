# TE:C-KeyOSD

A standalone key overlay for Windows, made for Tetris Effect: Connected.

## Usage
Run `KeyOSD.exe`. Drag to move, drag the bottom-right corner to resize, right-click for options
(change keys, keep aspect ratio, reset size, lock). Ctrl+Alt+L, or opening the .exe again, unlocks it.
Settings are saved to `keyosd.ini` next to the .exe. Run TE:C in windowed or borderless, otherwise the overlay will be hidden.

## Building

### Windows
1. Install [MSYS2](https://www.msys2.org), open its **UCRT64** terminal and run:
   `pacman -S mingw-w64-ucrt-x86_64-gcc`
2. Add `C:\msys64\ucrt64\bin` to your Windows PATH.
3. Double-click `build.bat`.

### Ubuntu
    sudo apt update
    sudo apt install g++-mingw-w64-x86-64
    sh build.sh

## Files
- `src/osd.cpp`: the whole program.
- `src/res.rc`: which icons get embedded in the .exe.
- `icons/`: button images.

## Credits
Based on the key OSD in [TETR.IO PLUS](https://gitlab.com/UniQMG/tetrio-plus) by UniQMG (MIT).
Icons by Deer / Cakeeh (MIT). The Zone icon is a modified version using their button frame.
See `LICENSE`.
