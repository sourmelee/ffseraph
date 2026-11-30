# Map 1201 chapter-ending native save

FFSeraph 0.1.280 accepts a normal save at the ship’s chapter-ending prompt
in story bank 4. The exact prefixes from the
[temple-return milestone](temple-return-279.md) recover the actual
Map 1201 event. The existing host opens the page and the native save keeps
the persistent state through the ordinary `init_load` path.

The retail Map 1201 event 0 in `mpkh4` sets persistent flag 2:1 in block
12 before requesting the save scene in block 14. On cold load its entry
condition at blocks 3–4 checks that flag and jumps past the prompt to block
17. When resumed normally the event keeps its existing continuation. The
new eligibility checks story bank 4, Map 1201, the scripted save modes,
and the resume flag. The native save format is unchanged.

Warm continuation and cold reload both reached story bank 5, world Map 1,
at (48,101), layer 0, frame 948980. The copy saved at the prompt restored
all 220347 RNG draws recorded at save time. Ordinary map reinitialization
then used one extra field draw at frame 945389. Warm and cold runs reached
the landing with 220352 and 220353 draws respectively and had the same
160130 battle RNG draws. Advancing a separate validation copy of the
warm RNG one draw made the persistent fingerprints agree at
`11108709761824367241`. Runtime and save RNG were left as produced by
each path.

The native-save regression covers the real entry script, both sides of
host acknowledgement, missing flag refusal, saving to disk, prompt
bypass, and progression into the following story bank. It also retains
the Map 1401 check. The production-path probe additionally loads the
Android-written ship save with Mobile assets and the Mobile-written ship
save with Android assets, then follows each to the landing.
The Release build, native-save and historical title/checkpoint contracts
passed in the integration build.

The actual prefixes are in
`build/temple-return-278/{android,mobile}-burst/stopped-session.ffsave`.
The production writes and logs are in
`build/chapter-save-1201-scratch/{android,mobile}-production.ffsave`
and `{android,mobile}-production.log`. No player slot or archived
checkpoint was overwritten.
