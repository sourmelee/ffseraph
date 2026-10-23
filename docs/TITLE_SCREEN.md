# Title screen and local PC checkpoints (0.1.113)

Interactive Opening Preview launches to New Game, Load Game, Options and Quit.
Keyboard arrows wrap through choices, Enter/Space selects, Esc returns, and the
mouse can point and click. Options provide saved Original/Chiptune soundtrack,
volume and mute. F3 also opens options from the title. Title idle, menus and
loading never advance the live story. The original 640x384 game image continues
to use integer-only nearest-neighbor scaling with the existing DPI policy.

During play, F10 opens Resume, Save Game, Load Game, Options, Title Screen and
Quit. Esc opens the original party menu in an idle controllable field, cancels
inside that menu, and opens desktop pause elsewhere. F5 goes straight to Save Game. Three slots display map, play time and save
date. Occupied slots require an explicit overwrite; the initial choice keeps
the existing save. Title Screen retains the current game under Resume. New Game
starts the real scenario0 runtime and clears only the in-memory session journal;
existing saved slots survive. R no longer restarts the opening while typing.

## Disk format and compatibility

Saves are `saves/slot-1.ffs` through `slot-3.ffs`, beside the executable. Audio
preferences remain the separate `opening-audio.cfg`. Automatic developer evidence
uses its own bounded reports folder; it never replaces these player slots. See
[automatic capture](AUTOMATIC_CAPTURE.md).
Saving uses a uniquely named temporary file, checked close and atomic Windows
replacement with write-through. Write failures preserve the previous slot.
Malformed, truncated, damaged and future-version records are rejected.

This is a PC checkpoint service, separate from the original Android save format.
It records the runtime version, initial PC RNG seed, content fingerprint of the
original asset directory, glyph-width fingerprint, frame/map/generation, state
fingerprint, retained unsupported boundary, timestamp, and a compact input
journal. It does not dump C++ objects, pointers, callbacks or resource owners.
Android save import and general cross-version migration are not implemented.
0.1.113 loads its own checkpoints and verified 0.1.97–0.1.112 records with identical game
data and text widths. Legacy records use the exact old fingerprint. The known
failed walking input at the7866/8226 Map1 handoff alone is removed, resuming the
verified prefix at that frame. Known0.1.98 Item/random-query stops also verify the complete old failed tick
before rebuilding the successful prefix. The archived0.1.99 common262 target18 stop
uses the same complete failed-tick verification and prefix reconstruction. The archived0.1.100
static-attack stop also verifies its original failed tick before resuming the new flash owner.
The archived0.1.101 death-stop record uses the same verified-prefix upgrade for
original death/drop cleanup. Archived0.1.102 disappearance stops verify their
complete failed tick before real strips resume once across formation numbers.
Active-particle checkpoints replay complete images, allocation order and identical
pixels. Archived0.1.103 target-fallback stops verify the complete old failed
tick before rebuilding the successful prefix and resuming native fallback once.
Archived0.1.104 AddStatus stops verify the whole partial-damage tick before prefix
reconstruction and exactly-once HP/status application. Queued-poison checkpoints
preserve pending HP and scheduler ownership. Archived0.1.105 victory stops verify
the complete9051 failed tick before rebuilding the successful prefix and entering
original victory once. A victory-wait save preserves original home movement and
fanfare reservation; archived0.1.106 reward stops verify their9063 failed tick before prefix
reconstruction and one8-gil grant. New post-gil/9064 checkpoints reconstruct
actual victory poses and wallet values. Archived0.1.107 EXP stops verify their
whole9064 failed tick before reconstructing the successful prefix; returned-field
saves reconstruct EXP and gil once, with actual HP/Poison and field resources. Other boundaries still reproduce
exactly. Loading never rewrites the old file.
The actual loaded RNG seed is retained by both manual saves and automatic
evidence. The archived0.1.109 active-menu checkpoint retains its exact state.

Each journal record is a tick (held key word and confirm), a name edit, default
name restoration, Help wheel scroll, or an explicit field-menu request.
The new request has its own journal kind so old ignored field Backspace inputs
keep their original replay meaning. Active-menu ticks and navigation are saved;
loading restores the menu phase, member, page and field pause. Identical ticks are run-length encoded.
Desktop pause/title time and presentation controls are excluded. The journal is bounded
to1,000,000 ticks and100,000 records; save files are limited to8MiB. The checksum
is portable FNV-1a for corruption detection, not authentication. Runtime slot
compatibility fingerprints are distinct from the SHA-256 evidence manifest.

## Loading and ownership

A load creates a new real FieldStoryRuntime with its original seed, binds its
own name/layout callbacks, and applies every input through existing contracts.
The candidate is advanced in chunks of at most256 actions, yielding after an
8ms budget between actions; individual resource-loading ticks can take longer.
The loading screen displays progress and accepts Esc cancellation. No replay
music or sound effects play. No instruction, pending service or unsupported
boundary is acknowledged to make a load succeed.

Publication requires the recorded final frame, map, generation, exact boundary
and state fingerprint. The digest includes battle words, persistent members,
RNG counts, exposed banks, actor words, party, inventory, wallets, names, name
entry, Help scroll, lifecycle count and event trace. All private runtime owners
are reconstructed by the same seed/input/data contracts. A failed or cancelled
candidate never replaces the live session. A loaded unsupported boundary stays
frozen, including repeated input. Saving a pending unsupported field service is
rejected. Audio playback remains a separate platform service: the current
track restarts from its beginning after loading, using current audio preferences;
old effects are suppressed. Sample position and an in-progress audio fade are
not restored. Game state and visual fades remain in the runtime.

## Verification

`title_checkpoint_contracts` writes/reads/restores both real story routes at
opening dialogue, naming, battle, Map1 input-ready, mid-step and completed walking.
It continues the loaded candidate, checks exact battle/RNG/member/actor state,
checks a custom name and default restoration, records Help scrolling and
retains the exact7866/8226 Map1 handoff, then mid-step and completed walking saves. It also rejects changed assets, text
metrics, runtime versions, corruption, truncation and mismatched final state.
A partial candidate cannot be published.

`title_frontend_windows` drives the actual hidden Win32 window procedure through
keyboard/mouse events. It verifies title idle, New Game, saved options, all three
independent slots, overwrite/cancel, pause/title/resume, disk loading, cancelled
loads, and damaged/mismatched saves without touching player files. It captures
menu and loaded-game images. `--frontend-test <scratch-directory>` isolates all
its files beneath a new run directory. Normal snapshots remain silent and use
no player save or preference files. `--screen title|load|options` captures the
menus explicitly; existing scripted snapshots keep the original direct route.

No FFOracle/FFSmith updates, original expected-output changes, or native-family
conformance promotion are part of this desktop milestone.

Known old Change/action4 and actor-animation/opcode21 boundaries use complete
failed-tick validation before rebuilding their successful prefixes. The genuine
Focus failure and preceding checkpoint both resume to identical112 battle frames.
Other unsupported boundaries retain their original meaning; no player save is rewritten.

Known old equipment-header/memory boundaries also validate the complete failed
tick before rebuilding the successful prefix. The captured112 header stop and
its preceding checkpoint open identical113 equipment views. Player files stay
unchanged; active equipment journals rebuild candidates, hand selection and swaps.
