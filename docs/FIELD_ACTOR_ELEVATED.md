# Actor speed commands and elevated cardinal walking - 0.1.45

`SetCharaCommand`, `MoveCharaAction`, `MtxAnmCtrl` and MATH native helpers in
libjniproxy.so provide the isolated original authority. Source: Decomp/Functions/
libjniproxy_c.c, FieldClass SetCharaCommand and MoveCharaAction; exporter pins the
binary SHA. No helper is stubbed and each call requires clean NULL guards.

Commands0x25..0x29 first restore temporary speed-1/-2 from normalSpeed, then
increase/clamp to constant0x33-1, decrease/clamp to0x32, select maximum, select
minimum, or restore baseSpeed respectively. The frequency word is preserved.
Property action0 does not select/reset an animation and continues the original
queue in the same call. Previous action, duration/elapsed, direction and packed
origin use the existing SetCharaCommand path; origin includes signed z/32.

Cardinal action2 moves pixel X/Y while retaining Z. Existing terrain/collision
checks and animation ownership remain in use. Flat no-wrap setup/motor fixtures
compare all50 actor words and sequence/phase/rate, including positive/negative Z,
0..12 ticks, temporary speed and distinct base/normal speeds. No terrain, jump,
wrap, layer-change or whole-frame parity is inferred from those isolated cases.
128 speed cases plus192 walk/motor cases pass unchanged ARM expected outputs.

The live actor6 packet at1407/Map101/event7/block9/payload3108 is
680604001b250303030303030303030303030303030303030303030303030303.
It increases speed to3, retains frequency4 and immediately starts the first of26
rightward walks with duration6 and z64. At1562 tile26,21/pixels848,688/z64 prove
completion. Subsequent real requests enter Map200 at1616 and Map1 at2254; the
existing map lifecycle preserves registry identity, wallets and resource parents.
Retain2255/Map1/event0/block3/payload44295/0x64, packet6401401000.

The0.1.44 handoff/report called0x25 a frequency increment. This label was wrong;
ARM comparison caught it before implementation checkpoint0.1.45. Expected outputs
were preserved; no old trace/test outcome depended on executing that command.
[Validation and hashes](../reports/actor-elevated-0.1.45.md).
