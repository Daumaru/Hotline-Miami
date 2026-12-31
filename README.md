# Hotline Miami (Steam) - Miami

Skips intro logos and the exit credits outro, restores the console-exclusive Russell mask, and adds windowed mode support to Original Hotline Miami.

## Features

- **Skip Intro Logos** - Skips the intro logos and goes straight to the main menu.
- **Skip Exit Outro** - Skips the exit music credits sequence and closes the game immediately.
- **Russell Mask** - Restores the console-exclusive Russell mask in the Prelude alley, unlocks it in the mask menu, saves it to your save file, and enables its black-and-white visual filter (Updated and Linux).
- **Windowed Mode (Original)** - Adds resizable windowed mode to the Original Windows version. Press `F4` in-game to switch between fullscreen and windowed mode (saved automatically).

## Install

### Linux (`.so`)

1. Download `Hotline Miami (Linux).zip` from [Releases](../../releases) and copy `Miami.so` and `Miami.ini` into your `hotline_miami` folder (next to `Hotline`).
2. Set Steam Launch Options to:
```
LD_PRELOAD="./Miami.so" %command%
```
(Or `LD_PRELOAD="./Miami.so" %command% -skip` to also skip the launcher.)

### Windows (`.asi`)

1. Download the 32-bit (x86) `Ultimate-ASI-Loader.zip` from [Ultimate ASI Loader Releases](https://github.com/ThirteenAG/Ultimate-ASI-Loader/releases).
2. Extract `dinput8.dll` from the zip and rename it to `winmm.dll` (or use the `winmm.dll` release) in your `hotline_miami` folder (next to `HotlineGL.exe` and `HotlineMiami_Original.exe`).
3. Download `Hotline Miami.zip` from [Releases](../../releases) and copy `Miami.asi` and `Miami.ini` into the same folder.

**Note for Linux / Steam Deck:** If the mod doesn't load under Proton, set Steam Launch Options to:
```
WINEDLLOVERRIDES="winmm=n,b" %command%
```
(Or `WINEDLLOVERRIDES="winmm=n,b" %command% -skip` to also skip the launcher.)

## Supported Versions

- `Hotline` (Steam, Linux, 32-bit x86, 14,639,706 bytes)
  - SHA-256: `6f04412d013dbffea0aaf3fbe8501799020a4da259a5817c276502fc2dca47e2`
- `HotlineGL.exe` (Steam, Windows Updated, 32-bit x86, 8,059,392 bytes)
  - SHA-256: `351d096ef0ce221a31416307904a4c10a18487fbe4da70bf2ac834029614f890`
- `HotlineMiami_Original.exe` (Steam, Windows Original, 32-bit x86, 20,668,187 bytes)
  - SHA-256: `252b78b10d42e657255a2320879cd6fb24bee0cac1c25d691471c23e644e8399`

## Configuration (`Miami.ini`)

If `Miami.ini` is missing, a default one is created automatically when the game starts. Linux uses the same first three settings.

```ini
[Settings]
; 0 = Play intro logos normally
; 1 = Skip intro logos and go straight to the main menu
skip_logos=1

; 0 = Play the exit music credits outro before closing
; 1 = Skip the exit outro and close immediately
skip_outro=1

; 0 = Original PC behavior (Russell mask disabled)
; 1 = Restore the console-exclusive Russell mask (Prelude alley)
russell_mask=1

; Press F4 in-game to switch between fullscreen and windowed (saved automatically)
; 0 = Start the Original version in fullscreen
; 1 = Start the Original version in windowed mode
windowed=0
```

## Building from Source

Outputs `release/windows/Miami.asi` (imports `KERNEL32.dll` only) or `release/linux/Miami.so` (links `libc.so.6` and `libdl.so.2` only).

### Linux (MinGW-w64 for `.asi`, `g++ -m32` for `.so`)

Install 32-bit `mingw-w64` (`mingw-w64-gcc` on Arch, `g++-mingw-w64-i686` on Debian/Ubuntu, `mingw32-gcc-c++` on Fedora), 32-bit `g++` multilib (`gcc-multilib` / `g++-multilib`), and `make`, then run:

```bash
make win
# or for native Linux .so:
make linux
```

### Windows (MSYS2 MINGW32)

Install [MSYS2](https://www.msys2.org/), open the **MSYS2 MINGW32** terminal, install the compiler (`pacman -S mingw-w64-i686-gcc make`), and run:

```bash
make WIN_CXX=g++ win
```

Or compile directly with 32-bit MinGW-w64 `g++` without `make`:

```cmd
g++ -Os -fno-builtin -fno-exceptions -fno-rtti -fno-ident -s -nostdlib -nodefaultlibs -shared -e _DllMain@12 -Wl,--no-insert-timestamp src/windows/main.cpp src/windows/skip_logos.cpp src/windows/skip_outro.cpp src/windows/russell.cpp src/windows/windowed.cpp -lkernel32 -o release/windows/Miami.asi
```
