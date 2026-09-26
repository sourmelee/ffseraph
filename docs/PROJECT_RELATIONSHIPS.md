# FFSeraph, FFOracle and FFSmith — who is authoritative for what

*Added 2026-09-22 from the FFOracle side as a documentation-only note (no FFSeraph code,
build, README, HANDOFF or version file was changed; the FFSeraph integrator may link or
fold this into its own docs). Full version:
`../../Python/docs/architecture/repository_relationships.md`.*

The workspace holds three repositories:

| Project | Role |
|---|---|
| **FFOracle** (`../Python`, formerly the "FFL/FFD Toolkit") | Source of truth for recovered behaviour: raw-format decoding, reverse engineering, the ARM oracle (original `libjniproxy.so` routines run under Unicorn), executable Python reference models, synthetic acceptance vectors, retail census, conversion / baking, contradiction tracking. |
| **FFSmith** (`../Engine`) | Experimental / reference runtime and broad gameplay prototype. Proves that field, events, cutscenes, menus, battles, audio and saves can run natively; its historical approximations are **not** evidence of original behaviour. |
| **FFSeraph** (this repo) | The intended final production engine: FFSmith's proven breadth where valid + FFOracle's recovered mechanics + a clean native architecture. |

**Rules for FFSeraph work**

1. Before reverse engineering a system, check FFOracle's spec (`../Python/docs/formats/*.md`;
   the battle system is `battle_resolution.md` and `battle_scripts.md`). Systems marked
   HIGH / ARM there were executed from the original binary and matched byte for byte —
   implement them rather than re-deriving them.
2. Acceptance: FFOracle's redistribution-safe vectors (`../Python/tests/fixtures/*_vectors.json`,
   schema notes in `../Python/docs/development/conformance_vectors.md`) are the
   language-independent contract; the Python models in `../Python/ffd/` are the readable
   reference.
3. If FFSeraph's own evidence contradicts FFOracle, the Android original decides: report it
   so it can be re-checked with the oracle and logged in
   `../Python/docs/reverse_engineering/contradictions.md`.
4. Evidence hierarchy: Android machine behaviour (ARM oracle) > Android decompile >
   Android retail data > Mobile > FFV > inference. FFSmith and FFSeraph implementations are
   evidence that an implementation works, never of what the original did.

Information flow: original evidence → FFOracle discovery → executable model → ARM / corpus
verification → portable vectors + spec → FFSmith reference and/or FFSeraph production
implementation → retail / story regression.
