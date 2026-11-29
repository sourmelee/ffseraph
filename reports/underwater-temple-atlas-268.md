# Underwater Temple weapon atlas and route

FFSeraph 0.1.268 starts from 0.1.267 at
`9f209701eb40d8330323a9a2657c3677c60768d7`. FFOracle authority is
`b913dbefd22cb44987d5195b772adb431a9007ab`.

## Reproduction and correction

The copied Chapter 4 route entered Formation 147 on Map 1002, frame
904493. Rendering frame **904876** in the legacy Mobile asset folder
stopped on effect **2/12**, swing animation **2/5**. The weapon
texture at key **0/9/6** was loaded from a **64×128** DAT. The
unchanged Android animation requested crop **(80,0,48,48)**. A
**128×64** PNG with the same key was present and byte-identical to
the Android folder's PNG.

FFOracle documents Android’s weapon compatibility table, resource
key and Android/Mobile layout differences in
`docs/formats/mobile_effects.md` §6. The Android boot table associates
each of its 17 listed weapon pictures with one swing layout. The
affected picture uses layout 5. Both local profiles use identical
Android effect and animation archives. Reading both local OBBs with
FFOracle found the same 128×64 raw harp texture in both archives
(SHA-256 `c6ea9b47ce52a2150ef832d20c73683aff3f3340fb170fcb01385fea00fb5e0f`).

The weapon asset owner now checks the retained animation's crop
origins when both files are available. A compatible DAT keeps
priority. If its canvas cannot supply the origins, a compatible PNG
can be used for the same packed key and palette. Reference counting,
edge sampling and the animation stay unchanged. A read-only scan
of 193 dual-file weapon variants in the legacy Mobile profile found
13 such PNG fallbacks, all for harp picture 9.

Original ARM `MtxAnmData::Draw` and the FFOracle OpenGL model
agreed at six draw calls across the three harp sequences with both
canvas sizes. The comparison used the original Android ELF
SHA-256 `4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`
and original `btlanm_sp.dat` SHA-256
`0b9dbcf49dc76934e35f9f3efcf2fc574c70f51473488ab79e2ec143298ce388`.
The asset choice is FFSeraph's compatibility behavior for legacy folders.

The captured `build/map1001-268/mobile/1002-capture/render-stop.session.ffsave`
now restores and renders on both asset sets at frame 904876, with exact
fingerprint **10315891761520068245** and **208027** RNG draws. Both use
a 128×64 atlas for key 0/9/6 in texture slot 35 with nine live references.
The synthetic atlas regression also verifies same-key selection, rendering
and release after the last reference.

## Campaign continuation

The route starts from the ordinary Map 1001 save and inherits its 20×
reward rates. It uses movement, interaction and battle inputs from copied
checkpoints. Android and Mobile matched at each listed endpoint.
Direction strings use 0 up, 1 down, 2 left and 3 right.

| Map | Input or event | Endpoint |
| --- | --- | --- |
| 1001 | Right staircase (22,10), route `33333000000000000033331311` | Map 1002, frame 903645 |
| 1002 | `1122222211111111122222200200000000` and talk up to the guard | Formation 147 victory, field frame 906964 |
| 1002 | `00` | Map 1003, frame 907036 |
| 1003 | `0` and talk up to the mermaid, then reload and walk `00000` | Map 1018, frame 907291 |
| 1018 | `0222000000033311` and Formation 133 victory | Map 1004, frame 909563 |

The latest safe checkpoint is **Underwater Temple 4F**, Map **1004**
at **(17,5)**, layer 0. Both copies reach runtime fingerprint
**684843429068812518** with **209529** RNG draws. Both profiles accept
the other profile's ordinary save, render 640×384, and settle at frame
**909605**, persistent fingerprint **7975376747740701302**.
The ordinary and exact saves are in
`build/map1001-268/{android,mobile}/1018-continue/`.

Moving on to the second Formation 147 guard via
`1111111111331311111111112222000022222` reaches spell **437**.
The stop prefix uses 1921 inputs and restores on both asset sets at frame
**911484**, runtime fingerprint **5630011332369963949** and **210054**
RNG draws. A single neutral tick reproduces the stop. Both copies are
in `build/map1001-268/{android,mobile}/1004-guard/`. The bank-1
script saves and restores the target set, rolls separately per target,
and invokes the shared attack-cast and apply paths. The observed
boundary is the enemy action owner in FFSeraph.

All **seven focused Release CTests** passed, covering weapon atlas
selection, battle effects, screen effects on both profiles, archived
checkpoints, native saves and the Windows title frontend. The guard
route also rendered sampled battle frames headless. Manual play
and a whole-game regression run remain outstanding. Battle admission
counts are unchanged.
