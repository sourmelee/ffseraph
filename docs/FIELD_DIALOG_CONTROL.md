# Generic dialogue/display controls

Runtime0.1.153 consumes a scoped subset of FFOracle
`a966923aae670491b05fa6e6eec4a02ac998b168`. The immutable dialog, message and text
models are authoritative; global gameplay/menu/presentation pins stay unchanged.

`0x30` stores whether its byte operand is nonzero in FieldClass byte0x5b0.
`0x31` clears that byte and map-name shown byte0x5b1, then calls the named
`SetMessageNextMode(0)` abstraction. It preserves the map-name ID, header mirror,
message contents and current mode. The existing message owner advances later
in the frame, emits message_end only on a real mode transition and retains
page-turn bookkeeping and the32-entry trigger limit. These operations do not
draw random numbers or pay resources. No map/event/spell ID chooses their owner.

Byte0x5b0 has a historical SkipMode name, but the text contract establishes its
speaker suppression and money-window gates; no fast-forward behavior is inferred.
The old C++ `nameShown` field stores the original window-position argument.
The explicit `windowPosition()` accessor documents that distinction.

After either new control runs, the preview uses the clarified speaker/position
gates and the money projection (localized system string0xcb, active wallet,
original named window/text coordinates and signed formatting). The existing
PC message skin, line metrics and font rasterization remain approximations.
Money geometry is original; it is not a claim of whole-renderer parity. Prior
pre-control presentation and fingerprints retain their old path. The adoption
marker persists across maps while map initialization still clears byte0x5b0.

Replay of an archived failed0x30/0x31 input first validates the exact complete
old failure, then reconstructs its successful prefix. New post-control
fingerprints include the mode flag, map-name state, message words/content,
window position/alignment and pending triggers. The marker does not enter any
historical fingerprint before an adopted opcode executes. Altered old and new
fingerprints reject.

## Proof and reproduction

Run `tools/dialog_control_contract.py` with the configured build Python. Its
import finder reads every FFOracle source dependency from immutable git blobs,
excluding the dirty working tree. It produces a new synthetic scalar fixture:
20 upstream ARM-derived opcode cases,108 reset/lifecycle projections and96
text-gate/geometry projections. No new original-binary calls are claimed. The
original binary hash and every model/dependency hash are in the authority report.

Build Release, then run `ctest --test-dir build -C Release -R
dialogue_control_contracts --output-on-failure`. The native tests exercise VM
decode, absent-owner retention, explicit service binding, PC advance, exact
deferred closure, paging/signed-wrap boundaries, full queues, localized money
formatting, display gates and real event-loop tail/next-pass timing.

Build the existing `tools/castle_lux_route_probe.cpp` with MSVC C++17,/O2,/MD,
the current `seraph_core.lib`, `gdiplus.lib` and `ole32.lib`. Its historical
`census` mode remains static. New `census-owners assets output.json` scans all
indexed chapter/map records and executes every retail0x30/0x31 site in six
isolated contexts: active/idle/page-turn modes crossed with old flag false/true.
No retail packets or dialogue are exported. Site passes do not admit whole scenes.

Its `run assets checkpoint metrics input output-directory` mode consumes the
archived Lux failure, frozen `reports/map-name-desktop-widths-150.txt` and the
new report input files. It validates the complete failure and resumes only its
successful prefix. Ordinary input then advances the scene. `input keys confirm`
adds one frontend-equivalent frame; `settle` uses the existing bounded planner.
The story journals, source/before/final replay and tamper checks are automated.
Two independent complete outputs compare byte-for-byte.

Run the battle census with `--implementation --implementation-runtime 0.1.153
--implementation-date 2026-11-05`,
an explicitly reviewed `--expected-seraph-head`, and separate output/work folders.
The full rerun's magic/command/script outcomes equal the retained152 census.
The153 report records that equality, complete-output hash and current probe hash
without duplicating3.7MB of unchanged per-record outcomes.

The milestone finalizer verifies the complete258-test Release result, historical
hashes and real saves. Render the new message/before/stop checkpoints through
`ffseraph_narration --test-checkpoint PATH --tick 0 --snapshot PATH`; screenshots
stay in ignored build storage. Read the milestone report for measured route and
coverage limits. Existing historical expected outputs are never regenerated.
