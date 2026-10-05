# Map-select bank reset — introduced0.1.34, integrated0.1.36

Current0.1.44: the same lifecycle runs the third real transition at1396,
from the pending`101,0,2,1,0,0` request produced1395 after actual story dialogue.
Retain1407/Map101/event7/block9/payload3108/opcode0x68 before actor6's queue.
[Message ownership/evidence](FIELD_MESSAGE.md); earlier boundaries below are historical.

Current0.1.43: the existing release/init/reset/load lifecycle is unchanged.
The actual Map100 event now awards300 gil and completes NPC2's pose/animation
lock sequence. Retain1289/Map100/event1/block6/payload2528/opcode0x36 (ReserveSE66).
See [current ownership](FIELD_STORY_MONEY.md) and [validation](../reports/story-money-0.1.43.md).
The earlier checkpoint descriptions below retain their historical boundaries.

Current0.1.42: the live actor8 queue completes and MapSelect reset runs again
before the story loads Map100 at1082. The retained boundary is1083/Map100/event1/
block0/payload2490/opcode0x07. See [view-tail continuation](FIELD_VIEW_TAIL.md).
The previous checkpoint details below remain historical.

`FieldBanks::resetForMapSelect()` implements the original
`FieldClass::InitFlagAndVariableOfSelect()`. It is independently callable and
tested, and now runs in the [live lifecycle](FIELD_MAP_LIFECYCLE.md) after
ReleaseProcess/InitInit and before LoadMap. The opening enters Map101 at832 and
Map100 at1082. The map-select implementation is unchanged.

## Reset and preservation

The original visits all six pages, clears three unpaged banks on each visit,
then restores the incoming page. The repeated clears have the same final state
as clearing each unpaged bank once. FFSeraph leaves the page unchanged throughout.

| Bank | Effect |
|---|---|
| Flag2 | Clear all3 words /96 bits |
| Variable2 | Clear indices0–31 only |
| Variable3 | Clear all24 map-local words |
| Flags0/1/3/4/5 | Preserve, including every persistent page |
| Variables0/1/4 | Preserve, including every persistent page |
| Special variables, map references, control motion | Preserve known/unknown state |
| Base/current page | Preserve, even an out-of-range current page |

Work indices32–511 alias the six80-word variable1 pages. They are accessible
through the existing work-bank reader but are outside GetVariableSize(2), which
returns32. Clearing the entire512-word storage would incorrectly erase persistent
story state. No change to current-page selection or fallback semantics is needed.

## Original evidence

`../../Decomp/Functions/libjniproxy_c.c`: InitFlagAndVariableOfSelect at113396,
GetFlagSize at120085, GetVariableSize at120095, SetFlagValue at120152 and
SetVariable at120362. The original ARM routines and helpers all execute natively
in `tools/export_map_select_arm.py`; no helper return values are prescribed.

The72 synthetic cases cover six base pages and twelve page-selection inputs,
with zero, all-one and deterministic random word patterns. Inputs include valid
pages, negative/out-of-range current pages and the255-or-higher base-page fallback.
Each fixture retains all922 words from+e464 through+f2c8, covering bank storage
and adjacent metadata, plus the GameClass global flag word. The exporter also
checks that the rest of field memory and all game memory remain unchanged and
rejects NULL accesses or unexpected stubbed calls. The native adapter reconstructs
the snapshot through public bank operations, including both work/page aliases.

An additional local check preserves optional scene metadata and unknown fields.
See `../reports/field-map-select-arm.json` for hashes and scope. Original and
FFOracle fixture expectations are never replaced with native outputs.

## Integration order

ModeInit case0x10000 calls this reset after UpdateMode has invoked InitInit and
ReleaseProcess, and before LoadMap. Integrating it directly into the0x41 request
would erase source work variables too early. Frame831 still ends the old event
dispatch and finishes its tail. Frame832 now runs teardown/initialization, this
reset, and destination loading in order. Live bank-sentinel assertions cover the
reset scope alongside the unchanged isolated ARM fixture.

Load, continue and reload modes use different reset routines and remain unsupported.
