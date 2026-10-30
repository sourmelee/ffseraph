# Castle Lux entry and native field map names — 0.1.150

Started clean at f82db3e6f4153319f7c873514792b2404aa45e61. The user selected
field presentation/story progression. The concrete milestone completes the
reported ShowMapName stop at map 600/event 30/block 0/payload 27980 and restores
its banner/visibility owners. No push occurs.

## Native behavior

Opcode 0x02 is a four-byte block. Any nonzero replace byte stores its signed BE16
name ID; every path sets the show flag. It does not wait. MoveMapName runs
after message/sentence work and before shake/view tails. It closes on the
native key mask 0xdf0174, or a new player-step-end trigger with the exact native
step-counter equality. Name IDs remain intact. DrawMapName requests the first
localized line, white at (320,26), flags 0x12, with a 640×36 / alpha 200 window at (0,8).
The PC window skin and pixel font remain explicit presentation seams. Existing
map load/reload behavior is retained. The new script-owned ID/visibility enters
the checkpoint fingerprint only after this previously unsupported opcode runs.

Only the map-name intake is adopted. Seven exact Git blobs pin the existing
gameplay dialog/frame references and the newer opcode/order/specification
references. The original 250-case dialog fixture remains review-only, with
its own SHA-256 recorded. No dirty sibling module or fixture is imported.
Gameplay 0.13.0, presentation 0.19.0, menu and Memorandom pins keep their other
owners. Native binary, decompile, private harness, exporter and fixture hashes
are enforced and archived in map-name-arm-150.json.

## Original failure

Actual Slot 3 is read-only and verifies at 13360/map 1/generation 19/tile (68,69).
The unchanged committed 149 library and 114 exact committed headers capture
ordinary collision-safe walking through real event 12 at (67,66), then the exact
original failure at 13407/map 600/generation 20. No setup overlay or live actor,
position, inventory, HP/status or RNG injection is used. The harness links the
unchanged library; this is not an unchanged whole executable claim. The older
user diagnostic's 8557 frame identifies the same packet, with different timing.

World, entry, before and complete failed checkpoints are archived. Entry and
before are byte-identical complete files: four physical files/three distinct
original journals. Every file is read/checksummed and replayed. Complete failed
state verifies before successful-prefix reconstruction; altered state rejects.
The original Segoe UI 16 replay metrics are recorded independently of the current
display font, preserving the real saved journal without modifying Slot 3.

## Verification

- Complete final Release build, then **255/255 CTests pass** in 1140.95
  seconds with eight workers, including all previous 253 targets.
- **640 original ARM calls**, zero NULL hits: 256 event store profiles, 256 native
  close predicates and 128 window/text/colour call plans. Field/result bytes
  outside the native stores remain exact. Native KeyTrigger and GetMapName
  execute; step/reference, MesCut/font/window/string callbacks are observed
  seams. X5/X6 are read directly for DrawWindow's height/alpha. Fixture and
  metadata regenerate byte-identically in a separate directory.
- **Two real routes**, resumed and independently walked. Both execute the
  actual packet and show name 307, Castle Lux, at 13408; hold through the arrival
  fade at 13420; dismiss at 13422; and begin normal walking at 13424. No boundary
  is skipped or live state inserted. Field control remains available.
- **12 output files / 5 distinct complete journals** fully read/checksummed and
  replayed. Complete byte-identical files alone supply deduplication. Existing
  original and newly saved states reconstruct the actual runtime and new owner.
- **40 read-only field renders/banner plans** and **five exact-frame inspected
  screenshots**, all rendered with `--tick 0`: visible, held, expanded, dismissed
  and walking. The expanded scene retains the original centered UI footprint.
  Desktop rasterization is not an Android GPU claim.
- **2,823 earlier artifact entries / 2,821 distinct frozen files /
  42 prior manifests**, including the command 47 review, retain SHA-256 and raw
  Git artifact bytes. Early control authority and all four actual player saves
  retain their hashes. No player-save write occurs; FFOracle/FFSmith remain
  read-only and unchanged.

Source and local binary hashes are recorded before the full run, and verified
again before freezing the evidence. Every snapshot points to its archived
complete source journal and saved frame. The final manifest freezes this new
evidence; mutable implementation/progress files continue under their Git commit.

## Diagnostics and boundaries

An initial capture driver waited for the idle actor's counter rather than
checking its movement state; the final driver uses actual native movement
readiness and ordinary menu/arrow input. An initial test setup needed its
explicit FieldBanks page constructor. Final live/native tests and the complete
Release build pass. These development diagnostics do not count as validation.
The default preview's extra 533 ticks are explicitly disabled for every capture.

Wider camera/backdrop/screen-filter work, opcode 0x96's 22-byte correction, other
field/story instructions, general Auto-battle, remembered-target cursor,
command 47 and persistent wait-effect release retain their boundaries. Whole
field-frame, menu/save-gating, font/widget and GPU conformance are not claimed.
See docs/FIELD_MAP_NAME.md for the native contract, source pins and reproduction.

One verified milestone is committed locally. commit-0.1.150.txt supplies the
GitHub Desktop description. Next story/presentation work is chosen by the user.
