=====================
Hotline Miami (Steam)
=====================

Skips intro logos and the exit credits outro, restores the
console-exclusive Russell mask, and adds windowed mode support
to Original Hotline Miami.

Features:
- Skip Intro Logos: skips the intro logos and goes straight to the main
  menu.
- Skip Exit Outro: skips the exit music credits sequence and closes the
  game immediately.
- Russell Mask: restores the console-exclusive Russell mask in the
  Prelude alley, unlocks it in the mask menu, saves it to your save file,
  and enables its black-and-white visual filter (Updated and Linux).
- Windowed Mode (Original): adds resizable windowed mode to the Original
  Windows version. Press F4 in-game to switch between fullscreen and
  windowed mode (saved automatically).

Install (Linux .so):
1. Copy Miami.so and Miami.ini into your hotline_miami folder (next to
   "Hotline").
2. Set Steam Launch Options to:
  LD_PRELOAD="./Miami.so" %command%
(Or LD_PRELOAD="./Miami.so" %command% -skip to also skip the launcher.)

Install (Windows .asi):
1. Download the 32-bit (x86) Ultimate-ASI-Loader.zip from:
   https://github.com/ThirteenAG/Ultimate-ASI-Loader/releases
2. Extract dinput8.dll from the zip and rename it to winmm.dll (or use
   the winmm.dll release) in your hotline_miami folder (next to
   "HotlineGL.exe" and "HotlineMiami_Original.exe").
3. Copy Miami.asi and Miami.ini into the same folder.

Note for Linux / Steam Deck:
If the mod doesn't load under Proton, set Steam Launch Options to:
  WINEDLLOVERRIDES="winmm=n,b" %command%

Supported Versions:
  Hotline (Steam, Linux, 32-bit x86, 14,639,706 bytes)
  SHA-256: 6f04412d013dbffea0aaf3fbe8501799020a4da259a5817c276502fc2dca47e2

  HotlineGL.exe (Steam, Windows Updated, 32-bit x86, 8,059,392 bytes)
  SHA-256: 351d096ef0ce221a31416307904a4c10a18487fbe4da70bf2ac834029614f890

  HotlineMiami_Original.exe (Steam, Windows Original, 32-bit x86, 20,668,187 bytes)
  SHA-256: 252b78b10d42e657255a2320879cd6fb24bee0cac1c25d691471c23e644e8399

Configuration:
Edit Miami.ini to toggle any feature. If Miami.ini is deleted, a default
one is created automatically when the game starts.
