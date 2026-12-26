# FFSeraph licensing and acknowledgements

## Console updater

Console builds link [Mbed TLS 3.6.8](https://github.com/Mbed-TLS/mbedtls/releases/tag/mbedtls-3.6.8)
under GPL-2.0-or-later, distributed here under GPLv3. The pinned source URL,
digest and module list are in `console_update/CMakeLists.txt`. The two ISRG
root certificates are from [Let's Encrypt](https://letsencrypt.org/certificates/).

## Original code

Copyright © 2026 FFSeraph contributors. Individual contributors retain copyright in their work.

The original project code is free software. You can redistribute it and modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 3 of the License or, at your option, any later version (`GPL-3.0-or-later`).

This software is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY, including the implied warranties of MERCHANTABILITY and FITNESS FOR A PARTICULAR PURPOSE. See the [GNU General Public License](LICENSE) for details.

## Credits

FFSeraph reconstructs the game engine. The anonymous maintainer directs the project and playtests the campaign. Contributors include developers and testers credited in the [README](README.md#credits), with AI assistance from Claude and Codex.

[Square Enix, Matrix Software and the original development team](https://www.matrixsoft.co.jp/products/979/) created the original game. All game names, trademarks, artwork, music, scripts, binaries and other original game material belong to their respective owners.

## Scope and disclaimer

This is an independent fan preservation project, unaffiliated with and unendorsed by Square Enix or Matrix Software. The software license grants no rights to the original game or to third-party material. Dependencies, bundled libraries, fonts, tools and externally sourced material retain their own licenses and notices.

The engine requires your own game data. Back up saves before testing a preview, especially before changing platforms or reinstalling the Android app.

## Press Start 2P

The second menu font is [Press Start 2P](https://github.com/codeman38/PressStart2P),
copyright 2012 The Press Start 2P Project Authors, bundled unmodified under
the SIL Open Font License 1.1. The source distribution includes the
[complete licence](third_party/pressstart2p/OFL.txt).

## Fusion Pixel 12

The third menu font is a subset of
[Fusion Pixel Font](https://github.com/TakWolf/fusion-pixel-font), copyright
2022 TakWolf, with parts of Ark Pixel Font, Cubic 11 and Galmuri, under the
SIL Open Font License 1.1. The source distribution includes the
[complete licences](third_party/fusionpixel/OFL.txt) and
[what was changed](third_party/fusionpixel/README.md).

## Monocypher

Local save transfer uses [Monocypher 4.0.3](https://monocypher.org/), released
by Loup Vaillant, Michael Savage, Fabio Scotoni and contributors. FFSeraph
uses the upstream CC0 option. The source distribution includes the
[complete upstream terms](third_party/monocypher/LICENCE.md).

## PicoJSON

FFSeraph uses PicoJSON 1.3.0 to read GitHub release records.

```text
Copyright 2009-2010 Cybozu Labs, Inc.
Copyright 2011-2014 Kazuho Oku
All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are met:

1. Redistributions of source code must retain the above copyright notice,
   this list of conditions and the following disclaimer.

2. Redistributions in binary form must reproduce the above copyright notice,
   this list of conditions and the following disclaimer in the documentation
   and/or other materials provided with the distribution.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
POSSIBILITY OF SUCH DAMAGE.
```

## PS3, PS4 and PS Vita packages

The PS3 package is built with [PSL1GHT](https://github.com/ps3dev/PSL1GHT)
under the MIT License, newlib, and GCC's C++ library under the GNU General
Public License version 3 with the GCC Runtime Library Exception.
The PS4 package is built with the [OpenOrbis PS4 Toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain)
and includes its open-source `libc.prx`, `libSceFios2.prx` and `right.sprx`
stubs under the GNU General Public License version 3. The PS Vita package is
built with [VitaSDK](https://vitasdk.org/) and its zlib, libpng, bzip2 and
pthread-embedded libraries.

All three use [SDL](https://www.libsdl.org/) and SDL_ttf under the zlib license.
The drivers in `ports/ps3/sdl/` and `ports/ps4/sdl/` are FFSeraph code for SDL
and use the same license. Portions of this software are copyright © The FreeType Project
([freetype.org](https://freetype.org/)). All rights reserved. Each package has the
license texts for its main libraries in a `notices` folder.

## Xbox 360 package

The Xbox 360 package is built with [xsdk](https://github.com/xenosworks/xsdk)
under the MIT License, newlib, and GCC's C++ library under the GNU General
Public License version 3 with the GCC Runtime Library Exception. It uses SDL,
SDL_ttf and FreeType as above, and the drivers in `ports/xbox360/sdl/` are
FFSeraph code for SDL under SDL's license. The `notices` folder has xsdk's own
third-party notices.

## Images

Images in this repository show only this project's own interface. Captures with
graphics, logos or other content of the original games stay in ignored local folders.
