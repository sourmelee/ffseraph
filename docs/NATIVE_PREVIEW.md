# Native rendering preview (0.1.15)

FFSeraph has a native Win32/GDI+ preview using the original background and enemy
48 assets. It is separate from the console battle-script harness. No Android
binary is executed, and neither Toolkit nor FFSmith is modified.

From FFSeraph:

```powershell
.\build.ps1 -Retail
.\build\Release\ffseraph_preview.exe '..\Android\proper_obb'
```

No asset copying is necessary. The existing asset directory supplies boot_data.dat,
btlanm_sp.dat, btlbg0_0.png and fldchr20_0.png. The resizable window preserves the
background aspect ratio. Left/Right select an animation sequence and reset its
clock; Space pauses/resumes; N pauses and advances one tick; Escape closes.

Sequence 13 is the preview default, not a recovered battle-state selection.
It has four keys of four ticks each, referencing frames 12,13,12,14, with an
unlimited loop over [0,16). Original local offsets (-24,-24) and horizontal flip
are applied. Automatic playback advances one original-data tick per 33ms Windows
timer message (approximately 30 ticks/s, without catch-up). This is a provisional
preview cadence, not recovered game timing. Original controller speed and game
update scheduling remain to be traced.

The actor's global anchor (360,390), 3x scale and background choice are diagnostic.
Formation placement, camera mapping, actor-level transforms, battle animation
selection, combat input and field navigation are not implemented. Footer HP/MP
are original enemy data, not a running battle. GDI+ is an initial presentation
host, not a claim of original renderer fidelity or a final cross-platform backend.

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
Enemy48 has 18 sequences and 17 rectangles. Sequences9/10 reference rectangles
10/11, which exceed the supplied sheet width and show a blocked label.

Model evidence: SetBtlEnemyParam c:79806 uses monster body56..59 for model,
variant and sub. SetBtlEnemyModel c:79247 selects LoadCharaImage for model>=512.
Enemy48 is model532/variant0/sub3: character20, bank0 entry2. LoadCharaImage
c:150471 resolves fldchr20_0 (with original variant0 fallback). mon532_0 would
be the wrong path. The animation frame table stores texture,y,x,width,height.

## Verification

The same draw routine exports deterministic PNGs without opening a window:

```powershell
.\build\Release\ffseraph_preview.exe '..\Android\proper_obb' --snapshot '.\reports\native-scene-preview.png'
.\build\Release\ffseraph_preview.exe '..\Android\proper_obb' --snapshot '.\reports\native-scene-tick4.png' --tick 4
.\build\Release\ffseraph_preview.exe '..\Android\proper_obb' --snapshot '.\reports\native-scene-tick12.png' --tick 12
```

Windows x64 build and 242 checks pass (196 synthetic,46 retail). Animation tests
cover key/loop boundaries, inclusive loop limits, held final keys, ordered loop
stopping, multiple parts, negative offsets, malformed spans and the retail cycle.
Tick0/4/12 PNGs were exported and visually inspected. Interactive timer, keyboard
and resize behavior have not been manually exercised. The next visual milestone
is original formation/camera placement and battle-driven animation selection.
