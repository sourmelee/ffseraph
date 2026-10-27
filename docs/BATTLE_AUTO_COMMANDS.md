# Automatic battle commands — 0.1.136

Confuse 11, Berserk 16 and pure Entice 393 share a bounded native spell owner.
Temptation 437 and Brain Crush 479 retain their separate special behavior.
No ordinary player Auto-battle repeat feature is added by this batch.

Party Confuse chooses random party mode2 for Rand9999 <=6999, otherwise random
enemy mode6. Self is eligible. Berserk alone chooses mode4 with no selected
enemy, reusing original cursor order. Combined statuses can choose all-enemy
mode5 when the first attack command has its original all-target flag. The
original SetCommand enforces at least a quarter-turn charge. An existing
menu is cancelled before replacing its command; ordinary guests still use
their original script. Enemy Berserk/Confuse choose their native absolute
target sides; a Confused enemy's bank0 hook2 takes precedence when present.

AddStatus processes basic Blind/Silence first, then automatic statuses, Poison,
Sleep/Paralysis and forms. Stone retains priority. Guard and command cleanup,
8/9-turn base and Confuse's Rand3 adjustment preserve native order. With both
bits added, Confuse initializes its counter and Berserk's counter is unchanged.
Cures accept actual removed bits within0x5f7f, clear commands and preserve
Confuse/Berserk counter words. InitATBWait already owns turn-based expiry;
physical HP hits already request Confuse/Sleep removal. Existing Berserk
physical damage revision is reused. No new save fields are introduced.

Physical target modes0/1/2/4/5/6/9 share original cached/resolved/alternate
lists. Mode0 falls back to random party when its chosen party member is not
eligible. Modes2/6 preserve candidate order, Taunt priority, original weighting,
RNG consumption and cumulative-roll boundary. Other target modes are bounded.
Overhead sequences3/10 use the retail animation; static enemy Berserk has the
original red fade, while Confuse alone has no added static tint. Complete
native palette-controller and texture states verify priority and restoration.

Reports include original ARM full-image comparisons, real menu input routes,
retail effects, replayed checkpoints and original135 spell captures. The full
old failed image is verified before an adopted boundary rebuilds its last
successful prefix. Altered files/states reject. The unchanged old131 friendly
target stop resumes a real physical hit that damages and wakes Nacht.

All four real slots, frozen historical evidence and sibling repositories are
preserved. The two-character level30 lab remains separate from normal Slot3.
Enemy form models, gradual Stone, Curse addition/presentation and enemy revival
remain bounded. No original GPU/pixel parity claim is made.

See [milestone evidence](../reports/auto-command-0.1.136.md) and
[frozen manifest](../reports/auto-command-fixtures.json).
