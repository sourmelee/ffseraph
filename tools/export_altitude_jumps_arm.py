"""Capture altitude-changing jumps with the frozen actor ARM harness."""
import hashlib
from pathlib import Path
import struct
import sys

ROOT = Path(__file__).resolve().parents[1]
harness = ROOT / "build/disabled-layer-arm-source/arm_harness.py"
binary = ROOT.parent / "Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so"
assert hashlib.sha256(harness.read_bytes()).hexdigest() == "8e189f3b7044463fbda3eafd39a990ef972f8bc94562fd54d1d41e68a9df6104"
assert hashlib.sha256(binary.read_bytes()).hexdigest() == "4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e"
sys.path[:0] = [str(ROOT / "build/arm-oracle-deps"), str(harness.parent)]
from arm_harness import ArmHarness

h = ArmHarness(str(binary), native=("_ZN10FieldClass", "MtxAnmCtrl4Exec",
    "MtxAnmCtrl10SetAnimeID", "MATH_", "GetParabolaY", "GameClass4Rand"), null_guard=True)
field, game, constants, types, layers, tiles, sheets, sheet, chip = [
    h.alloc(n) for n in (0x10000, 0x60000, 256, 64, 120, 128, 8, 8, 16)]
h.set_applet(game)
h.w64(game + 0x44c90, constants)
c = bytearray(256)
c[0x32:0x35] = bytes([0, 8, 8])
c[0x37:0x3f] = bytes([12, 10, 8, 6, 4, 3, 2, 1])
c[0x40] = 5
c[0x42:0x49] = bytes([0, 3, 7, 12, 19, 31, 45])
c[0x4a:0x50] = bytes([8, 16, 24, 32, 40, 48])
c[0x5a:0x5c] = bytes([16, 16])
h.write(constants, c)
t = bytes([0, 1, 0, 1, 5, 9, 13, 0, 1, 2, 3])
h.write(types, t)

queues = ([0xc, 0xc, 0xc, 0x31], [0xd, 0xd, 2, 2, 0x33],
          [0xd, 0xd, 0xc, 0x31, 0xd], [0xc, 0xc, 0xd],
          [0xc, 0xd, 0xc, 0x33], [0xd, 0xc, 0x31, 0x30, 0xc, 0x31])
# --diagonal: walk rows 4..7 inside the jump (s_MoveDirToMoves up-left, down-left, up-right,
# down-right). The first tail is the retail queue of Map 405 event 7 (actor 6) after its 0x30.
if "--diagonal" in sys.argv:
    sys.argv.remove("--diagonal")
    queues = ([4, 2, 0x31, 0x11, 0x86], [5, 0x33], [6, 6, 0x31], [7, 3, 0xc, 0x31],
              [4, 5, 6, 7, 0x33], [7, 7, 7, 7, 7, 0x31])
# --turns: turn rows 0x14..0x19, toward / away 0x1c / 0x1d and relative walks 8..0xa inside the
# jump (CommandToMoveDir's running direction; the controlled actor is slot 0 at (0, 0)). The first
# tail is the retail queue of Map 1000 event 27 block 90 (actor 1) after its 0x30.
if "--turns" in sys.argv:
    sys.argv.remove("--turns")
    queues = ([0x19, 0x19, 0x31], [0x14, 0xa, 0x31], [0x15, 0x16, 0xa, 0xa, 0x33],
              [8, 0x31], [0x1c, 0xa, 9, 0x31], [0x17, 0x18, 0xa, 0xd, 0xc, 0x31])
rows, calls = [], 0
for mode in (0, 1):
    for profile, tail in enumerate(queues):
        for span in range(4):
            case = len(rows)
            h.write(field, bytes(0x10000))
            h.w64(field + 0xfbc8, types)
            h.w32(field + 0xdc18, 8)
            h.w32(field + 0xdc1c, 8)
            h.w32(field + 0xdc38, 3)
            h.w64(field + 0xdc40, layers)
            for i in range(3):
                h.w8(layers + i * 40, 1)
                h.w64(layers + i * 40 + 16, tiles)
            h.w64(field + 0xdaf0, sheets)
            h.w64(sheets, sheet)
            h.w64(sheet, chip)
            for i in range(64):
                h.w32(field + 0xc68 + i * 200, -1)
            slot = 7
            actor = field + 0xc68 + slot * 200
            ctrl = field + 0x3e68 + slot * 0xf0
            a = [0] * 50
            a[0], a[2], a[3], a[4] = 6, profile % 3, 4, 4
            a[5] = (3, 4, 0, 15, 2, 15)[profile] * 32 + (span & 1) * 13
            a[11], a[12], a[16], a[18], a[20] = 1, 2, 4, 0x4c03, slot
            a[21] = a[22] = 144
            a[26], a[28], a[29], a[30] = 12, -1, 2, 1
            a[40], a[41], a[42], a[44], a[46] = 5, 2, 4, 1, 2
            command = 0x30 if span % 2 else 0x32
            q = [command, *tail] if mode else list(tail)
            a[34] = len(q)
            queue = q + [0] * (32 - len(q))
            h.write(actor, struct.pack("<50i", *a))
            h.write(field + 0x7a68 + slot * 128, struct.pack("<32i", *queue))
            h.w64(field + 0x9a68, field + 0xc68)
            h.w32(ctrl + 0x84, 2)
            h.write(ctrl + 0x88, struct.pack("<f", 7.25))
            h.write(ctrl + 0x94, struct.pack("<f", 1.5))
            h.w8(ctrl + 0x1a, 1)
            used = h.rand_sequence([0x31415926] * 100)

            def run(symbol, *args):
                global calls
                h.null_hits.clear()
                h.call(symbol, field, actor, *args)
                calls += 1
                assert not h.null_hits, (case, h.null_hits)
                assert all("GetRand" in name for name, _ in h.calls), (case, h.call_names())

            if mode:
                run("_ZN10FieldClass24SetCharaEventActionStartEPiiiii", 5, 4, 3, len(q))
            else:
                run("_ZN10FieldClass15SetCharaCommandEPiib", command, 0)
            duration = h.r32(actor + 26 * 4)
            elapsed = 0
            for _ in range((0, 3, duration, duration + 24 if mode else duration + 2)[span]):
                if mode and h.r32(actor + 29 * 4) != 4:
                    break
                run("_ZN10FieldClass14MoveCharaEventEPi" if mode else "_ZN10FieldClass15MoveCharaActionEPi")
                elapsed += 1
            state = struct.unpack("<50i", h.read(actor, 200))
            sequence = h.r32(ctrl + 0x84, True)
            phase, rate = (struct.unpack("<f", h.read(ctrl + n, 4))[0] for n in (0x88, 0x94))
            count = h.r32(field + 0xf2cc)
            assert count <= 32
            triggers = [h.r32(field + 0xf2d0 + i * 8 + j * 4, True) for i in range(count) for j in range(2)]
            rows.append([case, mode, command, elapsed, c[0x5a], 1, 4, 3, len(q), *a, *queue,
                         *state, sequence, phase, rate, count, *triggers, len(used)])

output = Path(sys.argv[1])
lines = ["SERAPH_ALTITUDE_JUMPS_ARM_V1", " ".join(map(str, c)), " ".join(map(str, t))]
lines.extend(" ".join(map(str, row)) for row in rows)
output.write_bytes(("\n".join(lines) + "\n").encode())
print(f"{len(rows)} altitude jump profiles, {calls} original ARM calls")
