# Castle Avalon ice tint

The ordinary File 1 route opened Castle Avalon's inner gate and used a
Cottage at the save point. Walking into the west wing reproduced an
unsupported binding for 6/54 variant 0 on Map 2500 at frame 2365252.
The exact prefix is at
`build/campaign-file1-327/avalon-west-wing-1/stopped-session.ffsave`.

The original effect has a non-drawing type-0 parent and an additive filled
rectangle. The screen-rectangle owner now accepts that layer structure and
accounts for held rectangles during scene release. It still requires a
rectangle and does not admit a texture or nested controller through this
predicate. The existing historical binding stop remains available.

The ARM witness uses ELF SHA-256
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
At frames 0, 29, 59, 60 and 61, the original holds one root and two endpoint
objects, with one additive filled rectangle and no animation bindings.
The C++ regression checks the same geometry, color, blend and release.

The 1.1.9 and 1.2.0 scans each covered 1,679 maps and 999 AddEffect commands.
The same packet appears seven times in story bank 11, on Maps 2116 and
2500–2505. The exact failed prefix now reaches frame 2365274 and renders
Map 2500. The ordinary route continued upstairs to Map 2501. All four
focused field-effect contracts passed, including the Mobile animation suite.
