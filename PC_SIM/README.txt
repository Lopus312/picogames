PicoPad PC compatibility layer (Windows)

This is a small, extensible compatibility layer, not a complete PicoPad or
RP2040 emulator. It implements the display, keyboard, random and WaitMs
functions used by Solitaire. KeyGet is nonblocking, as on PicoPad; WaitMs
uses Windows sleep and does not provide hardware-accurate timing. Unsupported
SDK functions fail at build time. Hardware access and audio are not simulated.

Install Visual Studio with the Desktop development with C++ workload. From a
Windows terminal in PicoPad\GAME, build Solitaire with:

	PC_SIM\build.bat SOLITAIRE

To build and start it:

	PC_SIM\build.bat SOLITAIRE -Run

From the PC_SIM directory, the equivalent command is:

	.\build.bat SOLITAIRE -Run

Bare game names are checked in the current directory first, then in GAME.
Explicit relative paths are resolved from the current directory.

The executable is SOLITAIRE\build\pc\SOLITAIRE.exe. The window represents a
320x240 display; resizing scales it. Close the window to quit. The PC uses a
Windows font, so text can differ slightly from the real device.

Controls: arrow keys move; Ctrl or Enter is A; Alt or Space is B; Shift is X;
Esc is Y. Z, X, C and V also act as A, B, X and Y respectively.

To port another game, add a pc.sources file to its directory listing its C++
source files, one relative path per line. In that game's include.h select
../PC_SIM/picopad_pc.h when PICOPAD_PC is defined and keep its SDK include
otherwise. Extend the compatibility layer for the SDK APIs the game needs;
a manifest alone cannot make arbitrary hardware-dependent games work.
