# Enemy forms and gradual Stone — 0.1.137

Enemy Mini and Frog reuse existing native status toggles. A pending model
change selects the alternate bank, preserving current object visibility and
cached color. Native priority is hidden/override image 66, Frog 82, Mini 83, then
the actual monster's original image/palette. The current controller index is
unchanged until action 21 completes. Original stack depth selects StartAction
or PlayAction; animate=false enters step 100 directly. Normal animation uses
native delay/cycle words, sound 45 (95 for boss flag), controller copy order,
old texture disposal, wait/status restoration and ResetAction. The existing
scene object is retained. Other transformation/script entry points stay bounded.

AddSlowlyStone begins status 0x100 at count 0 and schedules five-quarter native
turn time. Reapplication adds 5; ordinary status intervals subtract speed from
the timer and add 1 at expiry. Count >19 clears 0x100 and petrifies the party or
requests original enemy death. Native Stop, absent/KO/Stone/hidden skip rules,
completion-before-Poison/Sleep work, signed wrap and command cleanup are
preserved. Mixed unknown additions retain a boundary before writes. Actual
0x100 removal was already owned by the Stone cure helper and retains native
counter words. Golden Needle/Remedy/Esuna reuse that existing path.

Only pure Beak 359 and Petrifying Gaze 365 newly enter spell execution. Both
are enemy-only retail records; the debug party still has 211 learned player
spells, 38 admitted player IDs and 173 explicit family boundaries. No invented
player spell/item is added. Existing actual immunity and target rules apply.

SetStatusPal uses the original count-derived grayscale before existing timed
palette priority. Stone and Stop preserve their earlier priority. The original
sysanm entry 3/sequence 5 supplies the overhead icon. Full native controller/
texture states and read-only animation requests are compared; no GPU parity
claim. The resource/model loader is an existing source-composed PC adapter;
native model/texture/copy/sound requests plus actual cast/cure replay verify
its newly connected alternate-bank path.

Both old 136 captures stop after paying for a second actual Mini/Toad attempt.
Their complete failed image verifies before rebuilding the successful prefix.
Continuation never pays again. Altered states reject. Actual Mallet and
Maiden's Kiss, reapplication and Esuna restore original enemy models, then
victory/results and fully ready field return complete. No live gameplay-state
injection and no writes to real saves. Gradual Stone has isolated original
setter/spell/interval/cure/palette/display evidence; no natural enemy-encounter
replay is claimed. See the milestone report for exact validation and hashes.

An isolated runtime adapter regression covers party completion at count 19.
It first reproduced the missing guard-cleanup connection; the corrected
runtime now invokes original guard and command cleanup while retaining HP.
This synthetic status/interval setup writes no checkpoint and is separate
from the actual-input Mini/Frog replay evidence.
