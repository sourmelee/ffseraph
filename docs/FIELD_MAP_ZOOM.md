# Native map zoom — 0.1.90

## Authority and owned state

This milestone consumes the existing FFOracle 0.13.0 screen/event/frame contract
and original InitMapZoomInfo, SetMapZoom, MoveMapZoom, IsMapZoomActive and
Set3DMode source. It adopts no newer FFOracle checkpoint or model.
[Input pins](../reports/map-zoom-fixtures.json), [ARM evidence](../reports/field-zoom-arm.json).

The existing f9d0-based selection owner stores zoom at words 17..21:
current/from/to/count/frames, FC+fa14..fa24. InitInit already initializes the
current value from field_constant signed word a3 and clears the other words.
Opcode 0x72 decodes unsigned byte 1 times 16 plus 2048, signed BE16 duration and
a normalized wait flag. Generic service completion refuses it. The native
service preflights existing selection/constants owners, sets original state,
advances its PC once, and waits only when requested and count < duration.

SetMapZoom clamps target to signed BE16 constants 9f/a1 in original max-then-min
order, retains the previous current value as from, resets count to 0 and stores
duration unchanged. Zero duration assigns current immediately, with no end
trigger. Negative duration retains current and is inactive from count 0.

MoveMapZoom acts only when signed count < frames. It increments count with
32-bit wrapping, clamps the old count for the previous fraction, and adds the
difference between successive wrapped integer products/divisions to current.
It preserves original division-by-zero, INT_MIN division and overflow behavior.
The step reaching the duration appends trigger 0x21/0; a full 32-entry queue
preserves existing entries and drops that append with one diagnostic. A script
wait observes that type without consuming it or requiring a parameter match,
following scheduler MoveWait kind 0x15.

The live caller runs this producer after palette execution, only in current
view mode 1. A deferred view change does not run it early. Ordinary 2D field
frames and game-level Help pause it. Timed oblique and other unsupported
subsystems retain their previous boundaries.

## PC view adapter

`renderFieldStory` remains the existing unscaled inspection renderer, preserving
its current expected outputs. `renderFieldView` adds the original Set3DMode
inverse scalar 1/(zoom/4096) around the viewport centre when current view is 1.
It uses pixel-centre nearest sampling and reads the existing raster and owner;
no controller, RNG, actor, script or frame is advanced by drawing. Invalid zero/
negative zoom retains a drawing boundary.

This is a flat desktop composite adapter. Full perspective, oblique projection,
fog, separate far-plane treatment, Android filtering and GL parity remain PC
presentation seams. The raw raster already includes the flat far/effect composite;
this adapter does not claim original 3D geometry. No original golden output was
rewritten to validate it. Native raster tests check identity, a hand-computed
2x mapping, guard ownership and unchanged source pixels.

## Evidence and real continuation

512 separate original ARM records cover 256 setters and 256 producers, with
512 active queries. They compare all 22 selection words, complete trigger
queue/order/count, overflow diagnostic count and active result. This includes
reversed/signed clamp limits, zero/negative durations, signed counter edges,
wrapped products and full trigger queues. GetBuffToWord and MATH helpers execute
natively; only diagnostic printf is prescribed. Every call has a clean NULL guard.

A lossless transport of the unchanged 0.13.0 field_producers JSON supports
300 five-word zoom projections over 4,129 recorded frames. Only those words are
compared here; choice state, other producers, complete hooks/return and full
frame integration are not replayed. The whole producer family remains pending
and is not promoted into the registered 18-family conformance inventory.

Both actual New Game routes execute 7240000000, preserving original
current/from/to 3072/3072/3072 and count/frames 0/0. They continue through common
261's original flag/bank/call setup in the same frame. The next retained packet
is common 281/block 2/payload 18943/opcode 0x3d: an unsupported target-4 member
reference, reading member 0 equipment slot 4. Its condition is not guessed.

The original requested view mode remains 0 -> 1, deferred, and the original new
12-frame fade remains at full initial coverage before the stopped frame tail.
Tests retain its exact state and prove the real Map 1 raster remains nonblack
under that overlay. The inspected black capture is that real pending fade.
Party, healed members, battle result/RNG and completed lifecycle remain unchanged
on retry. [Full validation](../reports/map-zoom-0.1.90.md).
