"""Record original SetMessage append state using synthetic parsed lines."""

import hashlib
from pathlib import Path
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / "build/arm-oracle-deps"), str(ROOT.parent / "Python/tools")]
from arm_harness import ArmHarness, STACK, STACK_SZ


def main(output):
    binary = ROOT.parent / "Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so"
    assert hashlib.sha256(binary.read_bytes()).hexdigest() == (
        "4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e")
    h = ArmHarness(str(binary), native=("InitMessageInfo", "MATH_"), null_guard=True)
    field, game, constants, font = (h.alloc(n) for n in (0x10000, 0x60000, 512, 64))
    applet = h.set_applet(game)
    h.w64(applet + 8, font)
    h.w64(game + 0x44c90, constants)
    h.w32(game + 12, 2)

    def stub(fragment, result):
        symbol, = (name for name in h.syms if fragment in name)
        h.retval[symbol] = result

    h.retval["_Z7_MALLOCi"] = lambda args: h.alloc(args[0])
    blank = h.alloc(8)
    for symbol in h.syms:
        if "_STRDUP" in symbol:
            h.retval[symbol] = blank
    stub("GetMessageDataEii", h.alloc(8))
    speaker = h.alloc(8)
    stub("GetMessageNameDataEii", speaker)
    rows = ["SERAPH_MESSAGE_APPEND_ARM_V1"]
    profiles = [(3, 0, 3, 1), (3, 0, 1, 1), (3, 0, 0, 2), (3, 1, 4, 1),
                (3, 1, 9, 2), (3, 2, 7, 4), (4, 0, 2, 4), (4, 2, 3, 0),
                (4, 2, 9, 1), (2, 0, 2, 5), (1, 1, 3, 2), (0, 0, 1, 1)]
    for case, (page_size, page, old_count, new_count) in enumerate(profiles):
        h.write(field, bytes(0x10000))
        h.w8(constants + 0x6e, 7 * (case % 2))
        h.w8(constants + 0x70, page_size)
        old_lines = [h.alloc(8) for _ in range(old_count)]
        new_lines = [h.alloc(8) for _ in range(new_count)]
        old_array = h.alloc(8 * max(old_count, 1))
        for i, ptr in enumerate(old_lines):
            h.w64(old_array + 8*i, ptr)
        h.w64(field + 0x370, old_array)
        h.w32(field + 0x354, page)
        h.w32(field + 0x36c, old_count)
        stub("CalcStrLineCount", new_count)

        def parse(args):
            for i, ptr in enumerate(new_lines):
                h.w64(args[4] + 8*i, ptr)
            return 0

        stub("CreateStrParseMessage", parse)
        stack_args = STACK + STACK_SZ - 0x1000
        h.w64(stack_args, case % 2)
        h.w64(stack_args + 8, 1)
        h.null_hits.clear()
        h.call("_ZN10FieldClass10SetMessageEiiiiiiibb", field, 0, 50, 1, 12, 3, 0x11, 6)
        assert not h.null_hits, h.null_hits
        assert h.r64(field + 0x378) == speaker
        fields = [h.r32(field + offset, signed=True) for offset in
                  (0x340, 0x344, 0x348, 0x34c, 0x354, 0x358, 0x35c, 0x360, 0x364, 0x36c)]
        new_array = h.r64(field + 0x370)
        identities = {ptr: i for i, ptr in enumerate(old_lines)}
        identities.update({ptr: 100 + i for i, ptr in enumerate(new_lines)})
        identities[blank] = -1
        layout = [identities[h.r64(new_array + i*8)] for i in range(fields[-1])]
        rows.append(" ".join(map(str, (case, page_size, page, old_count, new_count, *fields, *layout))))
    with Path(output).open("x", encoding="ascii", newline="\n") as fixture:
        fixture.write("\n".join(rows) + "\n")
    print(f"{len(profiles)} native append layouts recorded")


if __name__ == "__main__":
    main(sys.argv[1])
