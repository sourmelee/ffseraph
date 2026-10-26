# Basic battle ailments — 0.1.130

Silence 5, Poison 28 and Esuna 20 now complete their native spell phases.
Compatible enemy records 374 and 429 reuse the bounded execution owner;
their presence in the family does not assert completed individual encounters.
The archived Poisona 3 execution remains on its earlier compatibility path.

The family accepts pure basic status additions or compatible cures in White,
Black and enemy categories, with no HP damage, timed status, script, special
handler, shared effect or persistent effect dependency. Formula IDs 0–2 are
accepted for these non-HP records. Actual retail admitted records are exactly
3, 5, 20, 28, 374 and 429. ID 3 was already supported.

Native hit calculation, target order, immunity filtering, source attribution,
cost and sealing rules are retained. A missed addition never receives the
eligible-target palette. Primary EFD effects, optional target palettes,
mirroring and staggering use the existing effect services.

## Status ownership

`AddStatus` owns pending Poison/Venom bits 0–1, Blind bit 2 and Silence bit 3.
Venom suppresses ordinary Poison; poison timers use the existing verified
signed native timer arithmetic. Silence cancels native singing, Runic and
chant words. A real persistent wait-effect payload remains an explicit
boundary before mutation; the native callback is separately recorded.

`ClsStatus` intersects the requested clear mask with actual actor status.
Blind and Silence clear directly. The original poison quirk is retained:
removing either actual poison bit clears both Poison/Venom bits, without
resetting their countdown words. Other actual removed ailments retain their
existing ownership boundary. Thus Esuna's retail mask 0x5f7f can cure the basic
bits now owned here, but does not silently clear unimplemented ailments.
Basuna's mask 0x5e00 contains none of these basic bits and remains guarded.

Static enemies use the original strength-64 fade: Silence yellow 0x808000ff,
Blind black 0x000000ff, Poison/Venom green 0x008000ff, in that priority order.
Stop retains precedence. Existing timed color priority and neutral restoration
remain unchanged. The full color/controller state uses the existing status
palette fingerprint owner, without a new checkpoint schema.

## Overhead markers

Read-only GUI drawing borrows original `sysanm.dat` entry 3 and `sysimg1_0.png`.
Sequences 0/1/8/9 represent Blind/Silence/Poison/Venom. `StatusDispDraw` and
the original `DrawBtlStatusAnime` wrapper determine visibility, sequence,
signed clock plus slot offset, truncated position, flip and color. Busy action
state alone does not suppress these ordinary markers. Static enemies retain
their native tint-only behavior. Existing Doom number drawing is independent.

The GUI owns these decoded images; no runtime texture allocation or gameplay
fingerprint changes during drawing. Original animation keys and local flip 7
used by Poison/Venom are supported by the bounded raster adapter. Native draw
requests and retail raster coverage are distinct evidence; whole Android GPU
pixel parity is not claimed.

## Replay and evidence

An actual old 0.1.129 Silence stop and independently captured successful prefix
are preserved. Full failed-state verification precedes prefix rebuilding;
altered states reject. Family migration names only the five newly admitted
retail IDs. Earlier generic AddStatus/ClsStatus stops first reproduce their
old partial image, then rebuild only when the first failing actor's actual
request is newly owned. Unowned or mixed requests retain their stop.

Four independent fixture families pin the original ARM binary, decompilation,
harness, exporter and fixture hashes. They compare complete battle images,
RNG/service order, palette/controller frames and complete read-only animation
requests. Real menu routes and full checkpoint replay are recorded separately
from isolated effect asset probes. See `reports/ailment-magic-0.1.130.md`,
`reports/ailment-magic-fixtures.json` and `reports/ailment-magic-validation-130.json`.

Sleep, confusion, stone, transformations, revival, Reflect/Runic interception,
chant refunds, scripted commands and additional effect dependencies keep their
explicit boundaries. Preserve ordinary Slot 3 and the separate Slot 4 lab.
