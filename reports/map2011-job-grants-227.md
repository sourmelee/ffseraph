# Map 2011 job and magic grants

Baseline `d487e2b` (0.1.226). Manual stop 421 reached Map 2011 event 11,
block 5 (payload offset 17009), at frame 206312. This was opcode
`0x6d` (LearnForgetJob). The following block uses `0x0e`
(LearnForgetMagic). Both now use the same persistent owners as the
Job menu and the field/battle magic lists. The magic operation only
writes the knowledge bit; it does not refresh member stats.

The source was FFOracle `40054778383c45c64c444536c5444e986958e3e8`,
`ffd/field/progression_ops.py`, `docs/formats/events.md`, and archived
ARM fixture `field_prog_vectors.json` (SHA-256
`a9b722c540d5a7ea0268bb36ccea074708b72dbe9c2c946bb68efd87fb1b5880`).
All 38 in-range specimens for these two opcodes matched through
native event dispatch. Ten synthetic out-of-owner magic specimens
hit explicit guards. Jobs at 20 or above cannot be learned, and
magic at 256 or above is ignored. Signed magic IDs −7 through −1
keep the original first-byte behavior.

The route started from a copy of the user's automatic recovery logged
under sequence 420. On both asset sets, ordinary walking and dialogue
reached event 11. It changed the learned job mask from 2 to 130 and
granted shared magic 49 (Sylph) to the active bag, with no RNG draw
during the conversation. The Job menu listed Summoner. A native save
round trip preserved both grants. The two runs reached field control
at frame 204455, with persistent fingerprint `13666404078676515467`.
Warrior, Thief and Monk were then granted by their own conversations
in the Android run. The Black Mage, White Mage, and Red Mage camp
conversations and the exit remain unverified on the continuous route.

Story op, native save, title checkpoint and Windows frontend contracts
passed. The 21 existing player saves were verified by hash. The manual
stop report and recovery copy remain in `build/jobs-227`. Entry 421 was
removed from the live stop list after verification. Entry 331 remains.
