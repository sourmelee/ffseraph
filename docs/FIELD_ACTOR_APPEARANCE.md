# Field actor appearance and animation selection — 0.1.117

`MoveScript0x5A` (ChangeNPCSprite) now uses the existing actor, image registry,
palette, movement and animation controllers. It is a general appearance service,
including sequence-only changes. It does not acknowledge a missing owner.

## Original contract

The nine bytes are opcode, source mode, replacement mask, indirection mask and
five operands: target event ID and four source parameters. The ten-word native
scratch is cleared first. Each low indirection bit resolves its operand through
bank2 work; upper mask bits have no effect.

| Source | Selected appearance |
| --- | --- |
| 0 | Explicit animation-parent entry, image ID, palette and sequence. |
| 1 | Persistent member ID: parent byte0xb9, image signed16 at0xb6, palette byte0xb8; sequence remains the target's previous sequence. |
| 2 | Current eight-slot party position, using the same persistent member fields; sequence remains the target's previous sequence. |
| 3 | Another owned actor's parent, registered image/palette and sequence; copying the target itself is supported. |
| Other | The original zero tuple, before replacement masks apply. |

Replacement bits1/2/4/8 select parent/image/palette/sequence. Unselected fields
retain the target's previous values. Even a zero mask executes the original
load/reset/bind steps. They occur in this order:

1. Resolve the complete tuple before changing the target, including aliases.
2. Load/share the actual field image registry entry and update its actor binding.
3. Run the existing verified0x90 stationary/reset command using the old metadata.
4. Store the new parent and sequence; compute animation base and logical
   look/previous-look with original signed32 wrapping arithmetic.
5. Bind actual `field_anm.dat` data, texture44+registry slot, selected sequence,
   rate and reset phase. The existing parent fallback applies above table count.
6. Refresh override flag0x8000. The player compares the first occupied active
   party member's appearance. NPCs preserve the original byte43 comparison,
   rather than treating bytes43/44 as a BE16 image here.

The reset command owns physical facing and movement direction. Replacing logical
look does not independently rotate them. Held poses keep their phase when the
actor's native advance bit2 is clear; this is the actual guard behavior.

## Evidence and limits

`tests/fixtures/actor_appearance_arm.txt` contains512 deterministic executions of
the original ARM64 dispatcher, with zero NULL accesses. They compare the whole
200-byte target actor, ten scratch words and ordered load/reset/bind calls.
Coverage includes all source modes, invalid-mode zero behavior, all16 replacement
masks, all32 indirection masks, self-copy, party holes/aliases and signed edges.

Three boundaries are explicit in this native matrix: image loading prescribes a
new registry slot;0x90 records its call without mutating actor scalars; animation
binding records its arguments. The original decoder, source lookups, mask math,
animation base/direction and override update execute natively. This matrix does
not claim GPU, filesystem or complete animation-controller parity. Live code
uses the pre-existing verified0x90 and actual image/controller owners. Separate
resource tests check reuse, sharing, last-owner release, cold replacement,
palette/texture binding, failures and unacknowledged services. Live-route tests
compare replayed registry owners and complete binding/clock state.

Missing actors/members, empty party sources, invalid registry owners, negative
image keys and unsafe negative animation parents/sequences retain guards. No
invalid original pointer access is promoted to success. Missing/corrupt assets
retain the existing decode-before-owner-mutation seam. Moving/turning jumps,
damage floors, collision-query type4 and later unrelated systems remain separate.

## Real story and checkpoints

The exact0.1.116 library and old headers replay the independently recorded New
Game seed1397051970 (0x53455242). At5634/Map400/generation13 the old partial state
is13836778143356707684; its successful prefix is8352684290243191836. Both are
archived separately. Migration validates the entire historical failed tick,
rejects altered partials, then reconstructs the successful prefix.

Actual packets at event3/block55/payload9053 and block56/payload9063 select
animation2 for actors10/11 (physical slots8/9). Both keep image111/palette0 and
shared texture50. The scene continues through actor movement, palette events,
the sentence and original name entry. It then retains the next jump-queue
boundary at6202/Map400/generation13: event8/block19/payload9742, opcode0x68,
bytes68040400023030. Actor4 receives two0x30 jump commands. The existing guard
mentions moving/turning destination evaluation, but this observed queue itself
contains no movement commands. No flags, party/status, inventory,
encounters or RNG state are injected to reach this route.

The query regression now anchors its own successful gate conversation at5480.
Its old115 unsupported output remains byte-for-byte archived; appearance recovery
tests independently validate that historical stop.117 accepts compatible97–116
saves. Active appearance, name entry and the new stop all replay; rendering is
read-only. Automatic capture and player files keep their existing contracts.

## Authority and reproduction

Gameplay35d1207868f7ef3b072d0d529b5b08a56b4bdb96, presentation
c0cc6681b255aace4c8695688b418df374d21897 and menus
b17a6a6af50daa34eaa3e5d0b1f527d9ee625b6b remain pinned. The clean committed
Oracle3b798b8beb6b3d5b587182600a2aa6cb926a14e8 and
Smith02eb9f47b5329a8fe9dfa7415cf3f2f616d9f7cc heads are unchanged. Frozen
committed comparisons show no0x5A correction to adopt. No sibling working source
is consumed or edited. Exact source blobs, hashes, native seams, captures and
fixture hashes are in the milestone manifests below.

- [Native execution metadata](../reports/actor-appearance-arm.json).
- [Exact old baseline](../reports/actor-appearance-baseline-116.json).
- [Committed upstream review](../reports/upstream-review-0.1.117.json).
- [Milestone and validation](../reports/actor-appearance-0.1.117.md).
- [Frozen artifact manifest](../reports/actor-appearance-fixtures.json).

Regenerate the native matrix with `tools/export_actor_appearance_arm.py`, using
the hash-checked original binary and `build/disabled-layer-arm-source/arm_harness.py`
from the exact gameplay commit, with its dependencies in `build/arm-oracle-deps`.
The exporter refuses mismatched binary/harness bytes. Run the two CTest targets
`field_actor_appearance_contracts` and `field_actor_appearance_live_story` against
the unchanged retail assets. The live executable optionally accepts a third
output directory to write only new117 captures. Never overwrite frozen evidence.
