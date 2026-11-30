# Inside Mt. Gulg field effects

Stop 760 recorded Map 808, event 11, block 52 and effect 4/6. The first
capture retained diagnostics. Stop 761 reproduced the same boundary and
retained an exact session before the failed input. Original stop history
and bundle files were preserved.

The archived session uses the desktop text widths
`reports/map-name-desktop-widths-150.txt`. On 0.1.285 it restores at frame
1108813, runtime fingerprint `17342127120669500075` and 253491 RNG draws.
The next neutral input reproduces the missing binding. The effect has a
screen source, a target tile and a bound animation layer. Later packets
in the same event use two targetable map coordinates. The generic coordinate
binding uses the shared affine renderer and the existing field effect pools.

| Event block | Effect | Active frames | Animation draws | ARM key fingerprint |
| ---: | --- | ---: | ---: | --- |
| 52 | 4/6 | 11 | 10 | `693d4a40bea1be39` |
| 55 | 4/121 | 54 | 146 | `6b0a4681d5065a2a` |
| 60 | 4/206 | 19 | 39 | `926beb9827b51497` |
| 62 | 4/206 | 19 | 39 | `f4849f14dc0703f7` |

The ARM ELF, effect and animation archive hashes are the same as those
pinned by `tools/export_field_screen_animation_arm.py`. The original ARM
and FFOracle model agree on four 70-tick runs, including endpoint state,
draw operations and pool release. The C++ render test matches the four key
fingerprints and draw counts, checks visible pixels and checks cleanup on
both expiry and field teardown.

The exact 1.2.0 retry reaches a rendered, controllable Map 808 at frame
1109275 with persistent fingerprint `6924027992144366915`.
The ordinary continuation is
`build/map808-286/continued/continued.ffsave`. The preserved input and
SHA-256 manifest are under `build/map808-286/intake` and its parent.

```powershell
build/Release/seraph_native_session_probe.exe <extracted-1.2.0-data> build/map808-286/intake/stop-01-before.ffsave <new-output> 1800 reports/map-name-desktop-widths-150.txt
```
