# Map-select bank reset — 0.1.34

`FieldBanks::resetForMapSelect()` implements the original
`FieldClass::InitFlagAndVariableOfSelect()`. It is a prerequisite for map101
initialization, independently callable and tested. The opening still stops at
frame832 before InitInit; this routine is not called early to bypass teardown.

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
would erase source work variables too early. The frame831 request and frame832
stop remain unchanged; old scene ownership and the destination's actors/resources
must be implemented before calling this method in the live transition.

Next work remains InitInit/ReleaseProcess and LoadMap actor/control ownership.
The reset portion is now established and should be reused at its original point.
Load, continue and reload modes use different reset routines and remain unsupported.
