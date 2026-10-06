# Player base statistics (0.1.5)

Current0.1.59: [native persistent-member derivation](BATTLE_MEMBERS.md) consumes
the frozen FFOracle full numeric/capacity contract (60 ARM records) and connects
actual New Game equipment/passive/knowledge state. This old zero-mastery probe
remains isolated. Nonzero-level true-path regrant and battle actor setup remain
explicit next dependencies; do not extend the old probe into gameplay.

Historical0.1.19 reconciliation: this remains a deliberately partial native probe.
FFOracle's job_progression.md, `ffd/jobs/progression.py` and `ffd/battle/derive.py`
now recover the fuller job/mastery/equipment/member-to-actor pipeline. Current-job
level scaling and real learned/shared state must come from those models and
proven field state. Do not extend the historical zero-mastery assumptions into
gameplay or use the older simplified `ffd/jobs/derive.py` as authority. The
historical evidence and next-step notes below are superseded by
[FFORACLE_RECONCILIATION.md](FFORACLE_RECONCILIATION.md).

Native level and job-growth loaders now feed the initial base-stat calculation.
This is SetJobStatus's numeric base path for explicitly zero mastery and zero
permanent boosts. It is not final combat initialization: equipment, passive
abilities, mastery, slot callbacks, game level limits and roster events remain.

Primary sources in Decomp/Functions/libjniproxy_c.c:

- ReadLevelData at 133397 copies boot section pointers +0x20..+0x24.
- LoadJobData at 133868 reads section +0x18; named/description records have
  126-byte bodies. Body bytes 9..15 become growth fields +0x1d..+0x23.
- SetJobStatus at 135845 scans experience thresholds to derive an index 0..98.
  Its base numeric path starts near 135918 and ends before equipment handling.

The level section starts with BE16 count 99, followed by 9-byte rows: signed
BE16 HP, signed BE16 MP, unsigned base-stat byte, signed BE32 experience.
The source's row accesses +2/+4/+6/+7 are relative to the section, including
the count header. The native reader exposes those as ordinary row fields.
Remaining section bytes are not claimed to be additional level rows.

Examples: row 0 is HP40, MP15, stat20, experience0; row 1 has experience45;
row 2 has HP59. Starting raw level 3 selects row index 2 in the inspection
probe. The probe explicitly rejects raw levels outside 1..99. Reconstructing
the original game-dependent level cap and experience scan is still pending.

For each of HP, MP, and the five stats, calculate base * 256 * jobPercent,
with 32-bit wrapping, signed divide by 100, and minimum 1. Add the matching
character attribute byte *256. Arithmetic-shift by eight, then clamp to 1..9999
for HP, 1..999 for MP, and 1..255 for the other stats. This preserves source
ordering and fixed-point arithmetic. No guessed equipment bonuses are applied.

The retail table has 33 jobs. Job 2 has HP138% and MP33%. Under the documented
zero-mastery/no-permanent-boost assumptions, character 0's pre-equipment output
is {71,21,12,12,11,5,5}. These are not asserted to be final prologue stats.

Validation: 11 new synthetic checks and 3 retail checks; all 124 pass.
Tests cover growth, character field order, fractional arithmetic, distinct caps,
32-bit multiplication, and malformed table boundaries. The inspection command
now prints these values with an explicit pre-equipment/zero-mastery label.

Next: reconstruct SetMemberEquipStatus and learned passive effects, then mastery
and actual opening party state before populating playable player actors.
