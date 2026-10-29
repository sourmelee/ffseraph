# Native rendering preview (0.1.16)

All preview game images use centered integer-only 1×/2×/3×
nearest-neighbor scaling with borders. Per-Monitor V2 awareness prevents Windows
from applying a fractional bitmap stretch. [Policy and resize verification](INTEGER_SCALING.md).

F8 expands map views for testing, F9 hides/shows debug panels and F11 toggles
borderless full screen. Display preferences persist independently of saves.
Opening Preview's dialogue and in-game menus use embedded pixel text.

FFSeraph has a native Win32/GDI+ preview using the original background and enemy
48 assets. It is separate from the console battle-script harness. No Android
binary is executed, and neither Toolkit nor FFSmith is modified.

Presentation repair (0.1.23): both preview windows now compose frames offscreen
before displaying them, preventing visible clears and partial draws. Reopen the
rebuilt executable to use the fix. See [flicker investigation](PREVIEW_FLICKER.md).

From FFSeraph:

```powershell
.\build.ps1 -Retail
.\build\Release\ffseraph_preview.exe '..\Android\proper_obb'
```

No asset copying is necessary. The existing asset directory supplies form.bin,
boot_data.dat, btlanm_sp.dat, btlbg0_0.png and fldchr20_0.png. Left/Right select a
sequence and reset its clock; Space pauses/resumes; N pauses and advances one
tick; R returns to the resting pose; Escape closes.

The default is sequence0, selected by the original enemy wait logic for an
explicit neutral actor snapshot. It is intentionally a static resting pose.
This is not execution of the actual prologue startup scripts. Sequence13 is a
walking cycle with four keys of four ticks each, referencing frames12,13,12,14
and looping over [0,16). `--sequence 13` or the arrow keys
selects it. Original part offsets(-24,-24) and horizontal flip are applied.

Automatic playback advances one tick per33ms timer message, approximately 30
ticks/s without catch-up. Controller speed and full game update scheduling
remain unrecovered. The preview's speed is explicitly provisional.

Version0.1.16 fixes the earlier source-rectangle axis error: original fields are
X,Y rather than Y,X. This was verified directly against ARM64, independently of
the Toolkit. All17 rectangles now fit; frames10/11 were never missing. See
[axis evidence](../reports/animation-axis-audit.txt).

Position is now derived from formation150: raw(140,116), controller base(156,140).
The steady battle background and actors share the original640x384 logical scene,
enlarged1.5x in the desktop window. See [placement evidence](BATTLE_PRESENTATION.md).
Background choice remains a preview selection; entry zoom, shake, encounter flips,
startup scripts, party actors and combat are absent. GDI+ remains an initial
Windows presentation host, not a claim of full renderer fidelity.

## Recovered animation contract

Evidence in Decomp/Functions/libjniproxy_c.c:

- MtxAnmData::SetData, c:36066: six relative section offsets; header animation
  count at +0, signed frame count at +4, image count at +6 and image slots at +8.
- MtxAnmData::Draw, c:36135: animation records are 16 bytes (key count/index,
  loop count/index). Loop records are signed 16-bit start/end/limit triples.
  Each loop is visited in order; time before its start stops the scan. Positive
  spans wrap if limit <1 or current time <= limit. Limit is not a repeat count.
- Keys are 8 bytes: signed duration, signed part count, 32-bit part index.
  Subtract durations until time becomes negative; hold the last key otherwise.
  Parts are 20 bytes: signed sprite/x/y at +0/+2/+4, DrawImageEx transform at +10,
  color at +12 and floating-point rotation in degrees at +16. Fields +6/+8 are
  not consumed by this Draw routine. All parts are preserved in file order.
- DrawImageEx, c:46598: transform1 mirrors horizontally; 2 vertically; 3 both.
  The preview implements those and identity0. It blocks nonwhite tint, nonzero
  rotation and other transforms. Negative/out-of-range sprite IDs are skipped,
  matching the original; out-of-sheet rectangles instead show a blocked label.
- MtxAnmCtrl::SetAnimeID, c:37052, resets the clock; Exec, c:37064, adds controller
  speed; Draw samples its integer clock. Preview sampling implements the integer
  stage only, with explicit nonnegative ticks and no signed overflow.

The native parser bounds each subsection and each referenced span. Empty
sequences and negative part counts are refused rather than dereferenced. The
preview requires the single external image slot [0]; other bindings are blocked.
Enemy48 has18 sequences and17 rectangles; all fit its256x512 sheet.

Model evidence: SetBtlEnemyParam c:79806 uses monster body56..59 for model,
variant and sub. SetBtlEnemyModel c:79247 selects LoadCharaImage for model>=512.
Enemy48 is model532/variant0/sub3: character20, bank0 entry2. LoadCharaImage
c:150471 resolves fldchr20_0 (with original variant0 fallback). mon532_0 would
be the wrong path. The animation frame table stores texture,x,y,width,height.

## Verification

The same draw routine exports deterministic PNGs without opening a window:

```powershell
.\build\Release\ffseraph_preview.exe '..\Android\proper_obb' --snapshot '.\reports\native-scene-preview.png'
.\build\Release\ffseraph_preview.exe '..\Android\proper_obb' --snapshot '.\reports\native-scene-tick4.png' --sequence 13 --tick 4
.\build\Release\ffseraph_preview.exe '..\Android\proper_obb' --snapshot '.\reports\native-scene-tick12.png' --sequence 13 --tick 12
```

Windows x64 build and262 checks pass(214 synthetic,48 retail). Tests cover
animation boundaries, source axes, malformed spans, signed formation positions,
center/background placement and enemy wait-selection precedence. Resting and
sequence13 tick4/12 PNGs were exported and visually inspected. Interactive timer,
keyboard and resize behavior have not been manually exercised. The next major
milestone is connecting real actor state, actions and input into a battle loop.
