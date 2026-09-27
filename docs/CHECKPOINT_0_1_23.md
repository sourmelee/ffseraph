# FFSeraph 0.1.23 checkpoint — 2026-09-27

Work began from 8ef5b91 with preserved uncommitted 0.1.21/0.1.22 changes. During
the continuation, those changes were independently committed as 7fba912, followed
by b730d61 (the effect implementation and reports). Final observed FFSeraph HEAD
is b730d61; version/documentation updates remain in the working tree. This agent
made no commits. FFOracle/Python is d0f752d and FFSmith/Engine is 189e0ce. Both
sibling working trees are clean and were not edited by this continuation.

Delivered: a native typed effect request, bounded effect archive/track readers,
original language selection, key/loop selection and isolated actor-state selector.
Effect resources now resolve through complete animation texture pairs. The native
preview prepares the opening logo assets at its existing stop; a separate CLI
inspects the same resource chain. See [FIELD_EFFECTS.md](FIELD_EFFECTS.md).

The actual opening selects effect 7/72, animation 7/3 and texture 3/38/0. Three
drawable layers share one animation and one 512 x 362 logo atlas. Original ICP
and Toolkit PNG decode to identical RGBA pixels. No guessed layer placement,
playback timing or completion was introduced. The window remains a narration
preview, stopping at frame 659 / event 3 / block 3 / offset 922 after test input
at frame 533. It now reports that visual resources are decoded and playback is
pending. This checkpoint does not advance the story beyond that command.

Validation:

| Suite | Synthetic | Retail/packet | Total |
| --- | ---: | ---: | ---: |
| Core reconstruction | 264 | 63 | 327 |
| Field reconstruction | 241 | 39 | 280 |
| Combined reconstruction | 505 | 102 | 607 |

All three CTest targets pass. Separately, 2,137 FFOracle BSC cases pass, for 2,744
combined checks/cases. Another 1,590 imported cases remain unimplemented. This
continuation adds 31 synthetic and 7 retail checks. Original-binary static audit
passes; upstream fixture hashes remain unchanged.

Native preparation succeeds using both the converted and original packed image
directories. Reports: `opening-effect-resources.txt`,
`opening-effect-resources-raw.txt`, `narration-effect-check.txt` and
`narration-effect-boundary.png`. The screenshot is a diagnostic stop, not a
rendered logo. Existing reveal/ready images remain from 0.1.22.

Next: type-3 effect property evaluation, live actor/object/controller and texture
ownership, original frame-tail/wait/removal integration, then drawing the opening
logo. Map rendering, camera/collision/movement and playable combat remain ahead.
No new playable-prototype calendar estimate is established.
