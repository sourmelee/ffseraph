# Stone, Mini and Frog (0.1.135)

| Operation | Retail ID | Native mask | Behavior |
|---|---:|---:|---|
| Mini spell | 6 | 0x0010 | Toggle Mini |
| Toad spell | 30 | 0x0020 | Toggle Frog |
| Break spell | 35 | 0x0040 | Party Stone; preserve HP, clear commands |
| Golden Needle | Item 427 / effect 305 | 0x0140 | Clear Stone and gradual petrification |
| Maiden's Kiss | Item 428 / effect 306 | 0x0020 | Clear Frog |
| Mallet | Item 429 / effect 307 | 0x0010 | Clear Mini |

Spell additions use the native hit/immunity/target rules. Mini/Frog application
XORs the requested bits and marks a model change. Frog additionally interrupts
the original chant flags and wait effect. Actual form clearing removes the
bits and marks the same model change; it does not toggle. Stone application
prioritizes its native dead-status/command cleanup. Party HP is retained.
The original enemy-side AddStatus Stone branch sets HP to zero; its subsequent
death/script handlers retain their existing individual ownership boundaries.

SetPlayerTransform preserves the native sound 45 → model → flag-clear order.
Existing resource owners select Mini image 4/animation 0, Frog image 2/animation
3, then restore the original job appearance. The live route retains the same
scene object, bound texture and complete image/palette/animation tuple.
Stone uses native multiply 0x707070ff and add 0x9a9a9aff palette colors.

ClearStatus checks the complete actual removal against 0x597f before writes.
Original ordering is retained: Stone/gradual/basic/Curse bits, poison and
Sleep/Paralysis cleanup, then form clearing. Stone clearing also clears gradual
petrification even when only Stone was requested; its old counter/timer words
are retained. Reflection then restores ATB and starts the original action 16.
Remedy, Basuna and Esuna share the newly owned removal bits their masks request.
Actual Confuse/Berserk or unknown requested bits remain guarded before any
partial cure. Gradual-stone addition/progression and enemy form models remain
separate; no general petrification-timer or enemy transformation claim.

The old 134 Mini failure is captured independently with its unchanged core,
matching header/helper and actual menu inputs. Complete failed-image validation
precedes prefix rebuilding; tampered states reject. Existing original-failure
validation paths stay authoritative. No live gameplay state is injected into
the new routes, and no real player slot is written.

Nine real spells prove Mini application/toggle-off, Frog, two Stone applications
and Esuna. Five real items prove all three specific cures, Remedy clearing both
form bits and empty Golden Needle consumption. Nacht attacks after recovery;
victory/results hand off at 11920 and the controllable field returns at 11936,
Map 1/generation 15. All uses retain actual MP costs and one-time inventory use.

Original ARM evidence compares 2,176 cast/use/effect phases and 1,280 status,
model-request and palette cases. Full battle images, RNG, native priority,
signed masks, command/ready-ring cleanup and ordered requests are compared.
Native dead-status/guard/command helpers execute unchanged. Recorded inventory,
sound/model and auto-status services use their existing verified runtime owners;
actual retail effects/models and complete saved-input replay provide separate
integration evidence. No original GPU/pixel parity is claimed.

The new private live helper checksum-checks every saved file and fully replays
each byte-identical complete file once; all distinct input journals replay.
Older frozen helpers and artifacts are unchanged. Exact source/asset/fixture
hashes, full regression totals and preservation are recorded in the milestone
report and fixture manifest. Local commit only; no push.
