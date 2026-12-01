# Cookie Clicker 3DS Homebrew

A Nintendo 3DS homebrew build written in C using `libctru` and `citro2d`.

## Controls
- **Touchscreen / A Button**: Bake cookies
- **D-Pad Up / Down**: Select building in the Store
- **X Button**: Buy selected building
- **START**: Exit to Homebrew Launcher

## How to Compile (`.3dsx`)
1. Install [devkitPro](https://devkitpro.org/wiki/Getting_Started) with the `3ds-dev` package group (`devkitARM`, `libctru`, `citro2d`, `citro3d`).
2. Open a devkitPro terminal in this folder and run:
   ```bash
   make
   ```
3. Copy `cookie_clicker_3ds.3dsx` to `/3ds/` on your Nintendo 3DS SD card and launch it via the Homebrew Launcher (or test in Citra / Azahar).
