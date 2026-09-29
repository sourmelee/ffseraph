"""Read-only comparison with Opus's effect renderer; not an original GL capture.

First run seraph_effect_tests with asset and output directory arguments to save
effect-0.rgba and effect-1.rgba. Only outputs under FFSeraph/build are written.
"""
from pathlib import Path
import hashlib
import json
import sys

import numpy as np
from PIL import Image

workspace = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(workspace / 'Python'))
from ffd.effects import keyframe as K
from ffd.effects.anime import AnimeData
from ffd.effects.lifecycle import RawEffectArchive
from ffd.effects.render import Canvas, render_ops

assets = workspace / 'Android/proper_obb'
out = workspace / 'FFSeraph/build/diagnostics'
library = (workspace / 'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so').read_bytes()
assert hashlib.sha256(library).hexdigest() == '4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
data = RawEffectArchive((assets / 'btlefc_sp.dat').read_bytes()).get(7, 72).data
anime = AnimeData.from_archive((assets / 'btlanm_sp.dat').read_bytes(), 7, 3)
texture = np.asarray(Image.open(assets / 'efcimg3_38_0.png').convert('RGBA'), dtype=np.float32) / 255
# Original MoveEffects camera conversion, followed by the centred field projection.
view = K.View(640, 384, K.ObjView(0, -42), K.ObjView(-320, -192),
              (320, 150), (0, 0), False, K.SineTable.from_so(library))
keys = [K.KeyFrameParam() for _ in range(data.nlayers)]
results = []
class ByteFramebuffer(Canvas):
    """Same reference geometry/blending, with FFSeraph's byte storage per draw."""
    def _blend(self, ys, xs, s, a):
        super()._blend(ys, xs, s, a)
        self.px = np.floor(self.px * 255 + 0.5).astype(np.float32) / 255

for tick in range(2):
    K.set_view_param(data, keys, tick, view)
    ops = K.draw_ops(data, keys, K.DrawCtrl(bound={1: True, 2: True, 3: True}))
    canvas = Canvas(640, 384, (1, 1, 1))
    canvas.translate(320, 192)
    render_ops(canvas, ops, {i: anime for i in (1, 2, 3)}, lambda g, e: texture if (g, e) == (3, 38) else None)
    reference = canvas.to_image().convert('RGBA')
    quantized = ByteFramebuffer(640, 384, (1, 1, 1))
    quantized.translate(320, 192)
    render_ops(quantized, ops, {i: anime for i in (1, 2, 3)}, lambda g, e: texture if (g, e) == (3, 38) else None)
    byte_reference = quantized.to_image().convert('RGBA')
    native_bytes = (out / f'effect-{tick}.rgba').read_bytes()
    native = Image.frombytes('RGBA', (640, 384), native_bytes)
    delta = np.abs(np.asarray(native, dtype=np.int16) - np.asarray(reference, dtype=np.int16))
    changed = int(np.any(delta, axis=2).sum())
    byte_changed = int(np.any(np.asarray(native) != np.asarray(byte_reference), axis=2).sum())
    results.append(dict(tick=tick, changed_pixels=changed, total_pixels=640*384,
                        max_channel_delta=int(delta.max()), byte_framebuffer_changed_pixels=byte_changed,
                        native_sha256=hashlib.sha256(native_bytes).hexdigest(),
                        reference_sha256=hashlib.sha256(reference.tobytes()).hexdigest()))
    native.save(out / f'effect-native-{tick}.png')
    reference.save(out / f'effect-reference-{tick}.png')
print(json.dumps(results, indent=2))
# FFOracle keeps float canvas values until export; FFSeraph stores bytes after
# each sprite. Keep that difference visible, and require exact byte-path parity.
assert all(r['max_channel_delta'] <= 1 and r['byte_framebuffer_changed_pixels'] == 0 for r in results)
