# Battle item results

Version0.1.157 consumes scoped Oracle authority
`10d02645de06db1880a7a95488c8aeeff42ece88`, without changing global pins.
The gameplay source is `ffd/battle/victory.py::battle_result` and
`battle_scene`, documented in battle_resolution.md §8.18. The later verified
`ffd/battle/text.py::battle_result_draw` supplies the drawing contract;
the older resolution document's presentation-residue note is superseded by
battle_text.md and its recorded vectors.

Victory phases201 and300 request scene3 when the distinct-drop count is
positive, otherwise scene4. On scene3 entry, the existing scene caller resets
its step/count/fade, then polls the existing IsBtlWait owner. BattleResult
step0 grants each of the ten positive id/count pairs in array order. The
existing AddItem primitive handles the active bag, stack cap99, first empty
slot, duplicate ids, and type0x19 items that are never stored. Seraph validates
the bag update on a copy before publishing it; missing resources still stop.

The window sets bytes3c..3f to20 00 10 01, counter6, wait bit0 and step2.
Confirmation after the counter expires closes it with SE1. Each unheld call
then adds24 to the close fade; the old value exceeding231 selects step100
and alpha255. Step100 requests EndBattle. The scheduler, BattleMain screen/
effect tail and top-message timer do not run in scene3. Existing EndBattle
writeback and field reconstruction remain the next owners.

The result is drawn after BattleDraw and its screen effects: localized title
0x108, original windows, ten array slots in two columns, original item icons,
names and counts, then the result fade. Row slots are not compacted. Display
ids are1..639 and only positive counts appear. Logical geometry follows the
verified contract; Windows font rasterization/window skin remain existing PC
presentation seams. Enter or Space continues after the short initial wait.

No new save format, input kind, random draw or spell-specific handler is added.
An older captured failure first reproduces its complete historical fingerprint
and exact failure mutation. Only after verification does the loader rebuild
the independently replayed successful prefix. Altered fingerprints reject.
The archived failure and the current player saves remain untouched.

`tools/item_result_contract.py` consumes the existing immutable Oracle vectors:
16 BattleResult cases,12 BattleScene state3 cases,16 result-drawing worlds.
It verifies their models against the recorded original expectations before
projecting the relevant state and drawing contracts for native tests. It does
not make redundant original-binary captures. The original library SHA256 is
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.

The retained Android formation1 stop is the canonical integration specimen.
Its original14535/map1/gen20 failure reproduces under the preserved156 core;
the new owner returns field control at14572/map1/gen21 and grants item420
once,0→1. Four checkpoints replay and reject tampering, and two independent
runs match byte-for-byte. No new story destination or real save write occurs.

The supplemental retail sweep covers all639 positive item records in120
contexts each: two active bags, stock0/98/99, grant1/99 and each of ten result
slots. It records only ids/outcomes and identifies487 monster definitions with
positive drop candidates. This measures the result boundary, not full-fight
completion. The existing whole-battle census remains a separate4,580-context
check; learned-spell admissions and predicates are unchanged.

```text
python -B tools/item_result_contract.py
cmake --build build --config Release
ctest --test-dir build -C Release -R battle_item_result --output-on-failure
```

No genuine RE blocker is demonstrated. Config/Quick Save/Save are already
committed in156. Job, Ability and Row remain distinct menu implementation gaps.
Keep the playable Lux story checkpoint unchanged until the next work scope is
selected; the recovered world-map journal is a regression specimen.

The full regression run passed264/265. The remaining historical test still
expected the old missing-owner boundary from the default runtime. It now selects
the existing compatibility flag explicitly, preserving all original assertions
and fixture bytes. The focused three-test rerun passes. Production sources,
library and all other executables remain byte-identical to the full run; the
sealer verifies this before reporting265 covered checks. Both logs are retained.
