# Shipyard battle stops and actor timing

The portable launcher recorded two different Map 1005 failures in
0.1.292. Stop #773 retains Wild Dance (spell 444) during Formation 80.
Stop #771 reaches battle scene teardown after defeat and rejects an
equipment-menu attachment. The original Save 1 and both stop records
were preserved. Only #773 includes an exact replay prefix.

## Pre-battle scene

Event 3, blocks 33 and 53, each supplies frequency 4 to a queue of
eight command 0x45 packets. In an exact trace of the player's earlier
inputs, both actors used base frequency 2, which produces 45 ticks per
command. The old run took 315 ticks between the first and eighth
commands for each actor.

The original Android MoveScript and MoveCharaEvent routines hold
frequency 4, select the stationary animation and advance one command
per actor update. Six direct ARM checks used the retail timing table,
the two packet actor IDs and three different base frequencies. All six
reach the eighth command seven actor updates after the first. The fix
preserves the queue's current frequency for explicit 0x45 commands.
The corrected trace of the player's inputs observes frequency 4, duration
zero and successive one-tick command advances for both actors.

Archived sessions replay their earlier waits before switching to current
behavior. FFSeraph 0.1.293 journals that compatibility mode when an old
save actually used it. Existing ordinary native saves still load through
their normal persistent-state path.

## Battle fixes

Bank-1 script 444 selects four or five individual physical attacks and
uses the original random targeting, effect, damage and inter-hit wait
operations. It now runs through the shared action-script runtime.
The real Wild Dance payload matched FFOracle in 32 direct original
ARM comparisons. The original Android ELF SHA-256 was
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.

The in-battle equipment menu attached a borrowed list handle as a
third widget item after attaching its real list and Back button. The
finalizer rejected the borrowed handle. The widget releases its two
actual owners and the battle image retains its existing reference.
The regression prepares a real equipment list, runs full scene teardown,
and retains the failure for genuinely unknown items.

## Retry and playable handoff

The exact #773 prefix has SHA-256
`c42bdfac56008234db541700aeb93c9d99d738d6e8e2819a18b73e64eca246ed`.
It restores at frame 1295333 with runtime fingerprint
`15784688328844398437`. Both asset sets run the recorded neutral retry,
render the battle and reach victory at frame 1296451. The first Wild
Dance executes five individual hits and spends no MP. The exact saved
continuation agrees at frame 1296751 on runtime fingerprint
`10647394009253384809`. Reopening it in 0.1.293 reproduces that endpoint.

The continuation applies Full Heal to a copy, then switches on the
shipyard elevator through the normal interact command. Portable File 26
is the ordinary save at Map 1005, tile (7,13), frame 1297399. Its
SHA-256 is `ced4b716734f61c7d9379f5a81b84adff113b9a4a18be5dec16f178a61bbfc2d`.
Android 1.2.0 and converted Mobile both load and render it and reach
persistent fingerprint `11732381501083064077` at frame 1297441.

The focused field actor, spell, battle script, battle return and title
checkpoint suites pass. File 1 and the other 40 pre-existing launcher
save files match their original hashes.
