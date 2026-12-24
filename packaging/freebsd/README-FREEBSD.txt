FFSeraph for FreeBSD
====================

This folder runs FFSeraph on FreeBSD without the launcher. It holds no game
data.

1. Install the libraries the game uses, and curl for its updates:
       pkg install sdl2 sdl2_ttf curl
2. On a Windows, Linux or macOS computer, open the FFSeraph launcher, prepare
   your game data as usual, then choose Export for device... It writes a
   folder named FFSeraph-data.
3. Copy FFSeraph-data into this folder, next to FFSeraph.sh.
4. Run ./FFSeraph.sh in a graphical session.

The game checks every data file when it starts and names anything missing or
incomplete on the title screen. Saves and settings are kept in saves/ here;
they load on any platform that uses the same game data.

Controls: a keyboard or a game controller that SDL recognises.

Requirements: FreeBSD 14 or 15 on the processor in the package's name. The
x86 package is for FreeBSD 14; FreeBSD 15 has no 32-bit x86 release.
