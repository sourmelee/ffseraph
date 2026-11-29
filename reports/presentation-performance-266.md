# Desktop presentation performance in 0.1.266

## Startup and artwork switching

The Android artwork path keeps only the overlay directory at startup. The
first request for Mobile artwork uses a background decode and switches at a
frame boundary after the complete set is ready. A corrupt overlay leaves
Android artwork selected and reports the error. Starting in Mobile mode
still loads the overlay up front so the first scene uses the chosen art.
The decoded overlay stays available for subsequent switches.

With the archived 1,040-texture overlay supplied and Android selected, three
title snapshot processes measured a median elapsed time of **1,116 ms**
before and **210 ms** after. Sampled peak working set fell from approximately
**404 MiB to 27 MiB**. The elapsed time includes process startup and writing
the title screenshot. This is a local measurement with warmed and cold file
cache samples, not a hardware-independent launch-time guarantee.

## Frame measurements

The advancing benchmark runs neutral game inputs and paints after each tick.
It measures software composition and blitting without the desktop timer,
controller or audio output. Archived Android fixtures use the same input
counts before and after each trial. The measured instrumented baseline was
25.6 ms p95 for 4K field, 38.4 ms p95 for 4K battle and 17.4 ms p95 for
1080p battle. A scanline-copy trial produced pixel-identical images but did
not improve those timings consistently. The trial is excluded from this release.

The 1280×720 handheld test used Manual 2× field zoom and an 8-pixel UI safe
margin. The scene filled the viewport, the minimap remained visible, and the
field sprite retained its terrain transparency. Its 60-frame baseline was
6.5 ms p95. This uses existing Display controls.

Local measurements, frame captures and build logs are under
`build/presentation-266`.

Both field and battle passed the Android–Mobile–Android switch. The
alternate pixels differed, the restored raster matched, and the gameplay
fingerprint and journal stayed fixed. A malformed overlay remained unused
at Android startup and was rejected on the first switch. Six Windows
presentation, control and rendering CTests passed.
