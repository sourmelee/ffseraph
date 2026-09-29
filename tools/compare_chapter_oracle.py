"""Read-only FFOracle comparison for the original English Prologue image effect.

Run seraph_effect_tests with its optional asset/output arguments first. No model
or upstream expectation is changed. This is reference-renderer parity, not GL.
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
from ffd.effects.lifecycle import RawEffectArchive
from ffd.effects.render import Canvas, render_ops

assets = workspace / 'Android/proper_obb'
out = workspace / 'FFSeraph/build/diagnostics'
library = (workspace / 'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so').read_bytes()
assert hashlib.sha256(library).hexdigest() == '4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
data = RawEffectArchive((assets / 'btlefc_sp.dat').read_bytes()).get(7, 8).data
texture = np.asarray(Image.open(assets / 'efcimg3_5_0.png').convert('RGBA'), dtype=np.float32) / 255
view = K.View(640, 384, K.ObjView(0, 8), K.ObjView(-320, -192),
              (320, 200), (0, 0), False, K.SineTable.from_so(library))
keys = [K.KeyFrameParam() for _ in range(data.nlayers)]
results = []
for tick in range(51):
    K.set_view_param(data, keys, tick, view)
    if tick not in (0, 16, 20, 30, 39, 50):
        continue
    ops = K.draw_ops(data, keys, K.DrawCtrl(bound={1: True}))
    canvas = Canvas(640, 384, (1, 1, 1))
    canvas.translate(320, 192)
    # This effect has one drawable layer; reference render_ops accepts explicit
    # resource markers separate from the original graphics calls.
    render_ops(canvas, [('layer', 1), *ops], {},
               lambda g, e: texture if (g, e) == (3, 5) else None, {1: (3, 5)})
    reference = canvas.to_image().convert('RGBA')
    native_bytes = (out / f'chapter-{tick}.rgba').read_bytes()
    native = Image.frombytes('RGBA', (640, 384), native_bytes)
    delta = np.abs(np.asarray(native, dtype=np.int16) - np.asarray(reference, dtype=np.int16))
    results.append(dict(tick=tick, changed_pixels=int(np.any(delta, axis=2).sum()),
                        max_channel_delta=int(delta.max()),
                        native_sha256=hashlib.sha256(native_bytes).hexdigest(),
                        reference_sha256=hashlib.sha256(reference.tobytes()).hexdigest()))
    native.save(out / f'chapter-native-{tick}.png')
    reference.save(out / f'chapter-reference-{tick}.png')
print(json.dumps(results, indent=2))
assert all(r['changed_pixels'] == 0 for r in results)
