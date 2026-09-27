# Preview flicker investigation — 2026-09-27

The user reported flickering text and sprites. Both Windows previews had the
same presentation defect: WM_PAINT passed the visible window DC directly to
draw(). Each draw cleared the client area, then painted the background, sprites
and text separately. Timer invalidation repeated this roughly every 33 ms, even
for the battle preview's static pose. Narration also repainted while paused.

WM_ERASEBKGND suppression did not suppress the explicit GDI+ Clear in draw().
Intermediate cleared or partly composed frames could therefore become visible.
Saving a snapshot captured only the completed drawing and masked this defect.

Both previews now share PreviewBuffer in src/preview_buffer.h. Drawing happens
in a reusable memory DC/bitmap; one BitBlt presents the completed frame. Resize
replaces the buffer; empty client areas skip drawing. Exceptions before copying
preserve the last displayed frame. Scoped painting always pairs BeginPaint and
EndPaint, and resize/destruction releases graphics handles. There is no fallback
that draws intermediate clears directly onto the window.

Narration also avoids timer invalidation while paused or stopped. Resize, expose
and key events still repaint. Active narration, including input holds, keeps its
original event timing. Game logic, font metrics, animation selection and the
provisional 33 ms timer are unchanged.

Validation:

- Eleven Windows presentation checks cover unchanged destination pixels during
  drawing, completed-frame copying, failure preservation, empty sizes, resize,
  clipping, repeated repaint/resize handle counts, reset and destruction.
- Battle sequence 13 at tick 4, narration hold at tick 533 and reveal at tick 293
  produce pixel-identical RGBA images before and after the fix. Snapshots use
  the same buffered path as window presentation.
- All four Windows CTest targets pass. Existing 607 reconstruction checks and
  2,137 FFOracle BSC cases pass; the 11 presentation checks are counted separately.

Reports: preview-buffer-pixels.txt, preview-buffer-checks.txt and
build-and-tests.txt under reports/. Comparison images are ignored build output
under build/diagnostics/. The checks verify the presentation mechanism and final
pixels; live monitor flicker was not recorded through automated screen capture.
Reopen the rebuilt ffseraph_preview.exe or ffseraph_narration.exe to try the fix.
Effect playback and story progression are outside this repair.
