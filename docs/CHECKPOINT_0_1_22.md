# FFSeraph 0.1.22 checkpoint — 2026-09-27

This builds on the preserved uncommitted0.1.21 work; repository HEAD is8ef5b91.
The new result is a visible, native English opening narration component, driven
by the original event runtime. The full field scene and playable game remain
unfinished. See NARRATION.md for source evidence, controls and boundaries.

Delivered: native six-language story reader; bounded English word layout;
sixteen-slot sentence engine; input-driven hold, mode2 color/line drawing and
shared wait9/trigger10 completion. The Windows viewer supplies native font
metrics and glyph drawing, preserving original engine tick ordering. PC font,
inspection backdrop and preview timer remain explicit presentation choices.

Corrected bank5/index4 from mainMode to language using its original GameClass
storage and message-loader consumer. English1 now takes the correct event3
branch after narration, stopping at image-effect0x25/block3/offset922.
No automatic input, party mutation, warp or encounter is introduced.

Validation completed:

| Suite | Synthetic | Retail/packet | Total |
| --- | ---: | ---: | ---: |
| Core reconstruction | 262 | 63 | 325 |
| Field reconstruction | 212 | 32 | 244 |
| Combined reconstruction | 474 | 95 | 569 |

All three CTest targets pass. Separately2,137 FFOracle BSC fixture cases pass,
for2,706 checks/cases combined;1,590 imported records remain unimplemented.
This continuation adds31 synthetic and7 retail checks. The fixed glyph width
and confirm edge in retail integration tests are explicitly labelled fixtures.

The Windows executable separately renders real text with measured Windows glyphs:
reveal at counter293, input hold at533, and original image-effect stop at659
after explicit test confirmation at533. Saved native snapshots were visually
inspected; headless original opening traces still stop at the absent font provider.
Reports: build-and-tests.txt, narration-preview-checks.txt, narration-reveal.png,
narration-ready.png, narration-after-input.png and field-binary-audit.json.

Original binary byte audit passes with new story argument/font-size evidence.
Upstream fixture hashes remain unchanged; Python/Engine were not edited. There
has been no whole-engine execution comparison against Android.

Next: original image-effect0x25 and resource ownership, remaining opening
presentation, then map rendering/camera/collision/movement. Tags, other writing
systems and sentence scroll drawing remain bounded follow-up work. The existing
battle preview is preserved. No updated playable-prototype date is established.
