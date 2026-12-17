FFSeraph for Linux devices
==========================

This folder runs FFSeraph on a Linux device without the launcher, for example
a Raspberry Pi or an R36S-class handheld. It holds no game data.

1. On your Windows or Linux PC, open the FFSeraph launcher, prepare your game
   data as usual, then choose Export for device... It writes a folder named
   FFSeraph-data.
2. Copy FFSeraph-data into this folder, next to FFSeraph.sh.
3. Run FFSeraph.sh. On handhelds that list scripts under Ports, copy this
   whole folder there and start FFSeraph.sh from that menu. FFSeraphGame
   also finds FFSeraph-data by itself when started with no arguments.

The game checks every data file when it starts and names anything missing or
incomplete on the title screen. Saves and settings are kept in saves/ here;
they load on any platform that uses the same game data.

Controls: a keyboard or a game controller that SDL recognises. If buttons do
nothing on a handheld, its firmware may need an SDL controller mapping
(SDL_GAMECONTROLLERCONFIG); please report the device name.

Requirements: Linux on 64-bit ARM (aarch64) with glibc 2.27 or newer and the
usual system C++ runtime. SDL2 and SDL2_ttf are included in lib/.
