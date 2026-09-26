# Battle cleanup reconstruction

Current0.1.19 reconciliation: FFOracle0.10.0 now specifies death hooks,
damage commitment, revival, results and action-end cleanup. The native snapshot
writeback API below is preserved, but those upstream discoveries are not yet
integrated. HP<=0 alone must not trigger death; monster revival restores full HP.
Historical research/next-step notes below are superseded by
[FFORACLE_RECONCILIATION.md](FFORACLE_RECONCILIATION.md).

Version 0.1.2 implements the party-state portion of `BattleClass::EndBattle` as
`writeBackParty`. It accepts explicit snapshots of up to five player slots and
returns updated snapshots. It is tested independently; the enemy-only CLI does
not fabricate a party to invoke it. This is not complete battle cleanup.

Evidence: `Decomp/Functions/libjniproxy_c.c:63425`, and the supplied retail ARM64
library's named EndBattle symbol at ELF VA 0x384b6c (decompiler VA 0x484b6c).
The disassembly is saved in `reports/end-battle-disassembly.txt`. Library identity
is the same SHA256 documented in `reports/binary-audit.json`. Source and machine
code agree on the writeback below; runtime equivalence has not been measured.

- Sum persistent fields +0x17c and +0x180 from active party actors whose battle
  status lacks mask 0xc0. These supply shared HP/MP recovery percentages.
- For each active actor, copy battle HP/MP to persistent +0x118/+0x11c.
- If battle control bit 8 is set and status lacks 0xc0, add personal recovery
  (+0x174/+0x178) to the shared percentages. A positive total recovers at least
  one point, otherwise battle maximum times percentage divided by 100.
- Arithmetic wraps at 32 bits before signed division, matching ARM instructions.
  Clamp the result only above, to persistent maxima +0x1f0/+0x1f4.
- When battle status bit 1 is set, clear bits 0 and 1 then set bit 0. Update the
  battle status too; persist only mask 0x20ff to +0x120. Clear persistent byte +0xb0.
- Inactive slots remain untouched. Status names and the meaning of byte +0xb0
  are deliberately unnamed until independently established.

The remaining EndBattle code frees temporary allocations, releases two animation
controllers for each active actor among 13 slots, resets/disposes palette entries
12 through 511, and clears current/requested battle scene words. If encounter
flags +0x7dd4 have bits 3 and 1 and control bit 9 is set, it replaces the saved
return mode +0x8bb0 with 3. Otherwise it preserves that mode. It conditionally
calls ReserveBGM(0,false), releases memory list 5, then calls ModeChange with the
saved mode. This is a mode request, not proof that a field has been restored.

These resource and mode services are not implemented. Next recover the actual
party snapshots and the origin of the saved return mode, then connect cleanup
to those services. Rewards are outside this function's reconstructed subset.

Verification: 14 new synthetic cases cover personal/shared recovery, excluded
and inactive members, rounding, nonpositive rates, distinct persistent maxima,
status normalization, overflow and slot bounds. Existing 17 retail checks remain
script/end-phase checks; they do not establish the original prologue party.
