# FFSeraph

Native PC reconstruction of Final Fantasy Dimensions from its decompiled Android
engine, with Mobile Java and the accumulated Toolkit research as supporting
references. Started 2026-09-19. Research harness version **0.1.0**.

The intended product is a native executable with recovered original game logic
and PC implementations of platform services. It will not execute the Android
binary or use FF5's executable as its host.

## Current result

**An initial native battle-script harness, not a playable game.**

- Compiles to Windows x64 using C++17 and the installed Visual Studio compiler.
- Reads the original `form.bin` and `bsc.dat`, without a Toolkit bake.
- Recovers mode-100 script entry lookup and a limited instruction subset.
- Implements battle variables/flags, comparisons, forward branches, actor
  identity lookup, and scheduler wait requests within the documented subset.
- Stops on unreconstructed behavior instead of inventing values or skipping it.
- 28 synthetic checks plus 6 retail-data checks pass (34 total).

Retail evidence: bank 0 formation 150 selects script 1000 and enemy 48. Under an
**explicit enemy-only test fixture**, three instructions execute before the
harness stops at byte 108065: `BSC_GetValue(type=2, key=9)` requires actor state.
The actual prologue party, HP, scheduler, and battle outcome have not been
reconstructed. This trace is not a claim that the prologue battle works.

## Build and verify

From this directory in PowerShell 7, with Visual Studio 2022 C++ tools and CMake:

```powershell
./build.ps1 -Retail
./build/Release/ffseraph.exe ../Android/proper_obb 150
./build/Release/ffseraph.exe ../Android/proper_obb 150 --enemy-only-fixture
```

The first probe stops before actor lookup because no roster is supplied. The
second explicitly supplies formation enemies only. Expected probe exit code is
**2 (unsupported boundary)**; this is not a successful battle. Exit 3 means a
scheduler wait, 1 means invalid input, and 0 means only that the selected
mode-100 script frame finished. The probe has a 1,000-instruction safety budget.

The build script normalizes duplicate environment variable casing in child
processes because this environment supplies both `Path` and `PATH`, which
otherwise breaks MSBuild. It does not change machine settings.

For another compiler/platform: standard CMake configure/build and CTest should
work, but only the Windows x64 Release build has been verified.

## Project boundaries

- Android routines are authoritative for Dimensions. Mobile Java clarifies
  intent but does not override Android differences.
- Toolkit parsers, annotations, and extracted assets remain useful evidence.
- FFSmith remains intact as a separate implementation and visual reference.
- FFSeraph may implement recovered original resource loaders directly. Its
  fidelity goal does not inherit FFSmith's baked-bundle-only restriction.
- PC input/window/audio/filesystem services will be implemented natively.
- Unsupported logic must remain explicit. A successful build is not proof of
  original-game equivalence.
- External game assets and original decompilation exports stay in their existing
  locations. This folder contains reconstructed source, tests, and project notes.

Start with [the reconstruction ledger](docs/BATTLE_SCRIPT.md),
[the next-session handoff](HANDOFF.md), and [the roadmap](docs/ROADMAP.md).
Saved test output is in `reports/`.
