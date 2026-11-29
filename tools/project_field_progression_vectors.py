"""Project FFOracle's synthetic ARM vectors for SetMemberLevel and ChangeJob."""

import hashlib
import json
import struct
import sys
from pathlib import Path

SOURCE = "a9b722c540d5a7ea0268bb36ccea074708b72dbe9c2c946bb68efd87fb1b5880"
MEMBER_BASE, MEMBER_SIZE = 0x1A180, 0x4C4


def apply_runs(image, runs):
    for offset, hex_bytes in runs:
        data = bytes.fromhex(hex_bytes)
        image[offset:offset + len(data)] = data


def values(image, member, offsets):
    base = MEMBER_BASE + member * MEMBER_SIZE
    return [struct.unpack_from("<b" if offset == 0x114 else "<i", image, base + offset)[0]
            for offset in offsets]


def signed_word(value):
    return value - (1 << 32) if value >= (1 << 31) else value


def main(source, output):
    data = Path(source).read_bytes()
    if hashlib.sha256(data).hexdigest() != SOURCE:
        raise ValueError("Unknown ARM progression vector source")
    lines = ["# FFOracle field_prog_vectors.json " + SOURCE]
    for index, row in enumerate(json.loads(data)["vectors"]):
        state, expect = row["state"], row["expect"]
        opcode = state["op"][:2]
        if opcode not in ("7c", "0b"):
            continue
        original = bytearray(0x50000)
        apply_runs(original, state["gc"])
        if opcode == "0b":
            learned_jobs, = struct.unpack_from("<I", original, 0x21524)
            dispatch = expect["hooks"][0][1:] if expect["hooks"] else [-1, -1]
            lines.append(f"J {index} {state['op']} {learned_jobs}")
            for row_values in (state["bank2"], expect["work"], dispatch):
                lines.append(" ".join(str(signed_word(value)) for value in row_values))
            continue
        final = bytearray(original)
        apply_runs(final, expect["gc"])
        hooks = [hook[1] for hook in expect["hooks"]]
        # The synthetic oracle pads its table, while the retail table has 99 rows.
        if any(values(final, member, [0x114])[0] >= 99 for member in hooks):
            continue
        side = struct.unpack_from("<i", original, 0x21424)[0]
        party = struct.unpack_from("<8i", original, 0x21428 + 0x20 * side)
        exp = bytes.fromhex(state["exp"])
        table = [struct.unpack_from(">i", exp, 9 * lv + 7)[0] for lv in range(99)]
        lines.append(f"V {index} {state['op']}")
        for row_values in (party, state["bank2"], table, [len(hooks), *hooks]):
            lines.append(" ".join(map(str, row_values)))
        common = [0x114, 0x38, 0x118, 0x11C]
        for member in range(24):
            before = values(original, member, common + [0x1F0, 0x1F4])
            after = values(final, member, common)
            lines.append(" ".join(map(str, before + after)))
    Path(output).write_text("\n".join(lines) + "\n", encoding="ascii", newline="\n")


if __name__ == "__main__":
    main(*sys.argv[1:])
