"""Verify relative field actor dispatch and census its retail queue sites."""
from collections import Counter
import struct
import sys

sys.dont_write_bytecode = True
from battle_capability_census import R, git, sha, write

ORACLE = '10d02645de06db1880a7a95488c8aeeff42ece88'
BINARY = '4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
COMMANDS = (8, 9, 10, 28, 29)


def census(root):
    from ffd.events.android import parse_android_event_pack
    from ffd.maps.mobile import parse_mpkh_index
    maps = blocks = queues = 0
    relative = []
    counts = Counter()
    for chapter in range(16):
        index = root / f'mpkh{chapter}.dat'
        if not index.exists():
            continue
        for pack, entries in enumerate(parse_mpkh_index(index.read_bytes())):
            data = (root / f'mpk{chapter}_{pack}.dat').read_bytes()
            for map_id, offset, size in entries:
                maps += 1
                events = parse_android_event_pack(data[offset:offset + size])
                assert not events['parse_error'], (chapter, map_id, events['parse_error'])
                for e in events['events']:
                    for block, packet in enumerate(e['scripts']):
                        blocks += 1
                        if not packet or packet[0] != 0x68:
                            continue
                        queues += 1
                        queue = packet[5:5 + packet[4]]
                        assert len(queue) == packet[4]
                        uses = Counter(c for c in queue if c in COMMANDS)
                        if uses:
                            counts.update(uses)
                            relative.append(dict(chapter=chapter, map=map_id, event=e['event_id'],
                                                 block=block, relative_counts=dict(sorted(uses.items()))))
    return dict(map_records=maps, field_command_sites=blocks, actor_queue_sites=queues,
                affected_maps=len({(e['chapter'], e['map']) for e in relative}),
                affected_queues=len(relative), occurrences=dict(sorted(counts.items())), sites=relative)


def native(binary):
    from arm_harness import ArmHarness
    helpers = ('_ZN10FieldClass', 'MtxAnmCtrl4Exec', 'MtxAnmCtrl10SetAnimeID', 'MATH_')
    h = ArmHarness(str(binary), native=helpers, null_guard=True)
    field, game, packet, result, const, types = [h.alloc(n) for n in (0x10000, 0x60000, 256, 80, 256, 64)]
    layer, tiles, sheets, sheet, chip = [h.alloc(n) for n in (40, 128, 8, 8, 16)]
    h.set_applet(game)
    h.w64(game + 0x44c90, const)
    c = bytearray(256)
    c[0x32:0x35] = bytes([0, 8, 8])
    c[0x37:0x3f] = bytes([12, 10, 8, 6, 4, 3, 2, 1])
    c[0x40] = 5
    c[0x42:0x49] = bytes([0, 3, 7, 12, 19, 31, 45])
    c[0x4a:0x50] = bytes([8, 16, 24, 32, 40, 48])
    t = bytes([0, 1, 0, 1, 5, 9, 13, 0, 1, 2, 3])
    h.write(const, c)
    h.write(types, t)
    h.w32(chip + 4, 15)
    rows = []
    # Opposite quadrants, ties, same-cell refusal, both physical/visible
    # facings, temporary speed, and actor collision with the wait/skip bit.
    positions = ((0,0),(-2,-1),(1,-2),(2,1),(-1,2),(-1,-1),(1,1),(-1,0),(0,1),(1,0))
    for cmd in COMMANDS:
        for dx, dy in positions:
            for variant in range(8):
                h.write(field, bytes(0x10000))
                h.w64(field + 0xfbc8, types)
                h.w32(field + 0xdc18, 8)
                h.w32(field + 0xdc1c, 8)
                h.w32(field + 0xdc38, 1)
                h.w64(field + 0xdc40, layer)
                h.w8(layer, 1)
                h.w64(layer + 16, tiles)
                h.w64(field + 0xdaf0, sheets)
                h.w64(sheets, sheet)
                h.w64(sheet, chip)
                for i in range(64):
                    h.w32(field + 0xc68 + i*200, -1)
                    h.w32(field + 0xc68 + i*200 + 80, i)
                slot = 7
                actor, control, ctrl = field + 0xc68 + slot*200, field + 0xc68, field + 0x3e68 + slot*0xf0
                player = [0]*50
                player[0], player[3], player[4], player[18] = 125, 4+dx, 4+dy, 0xc40
                player[21], player[22] = (4+dx)*32+16, (4+dy)*32+16
                h.write(control, struct.pack('<50i', *player))
                h.w64(field + 0x9a68, control)
                a = [0]*50
                a[0], a[3], a[4], a[5], a[6], a[7] = 8, 4, 4, (variant%3)*32, variant%4, 2
                a[11], a[12], a[16], a[17] = 1, -2 if variant%2 else 2, 2, 1
                a[18] = [0x4c02,0x4d02,0x4e12,0x4c12,0x4c42,0x6c42,0x4d42,0x6d42][variant]
                a[20], a[21], a[22] = slot, 144, 144
                a[23], a[24], a[25] = variant%4, (variant+1)%4, (variant+1)%4
                a[26], a[29], a[30], a[38], a[40] = 12, 2, 1, 0x404, 5
                a[41], a[42], a[44], a[46] = 2, 3, 1, 2
                h.write(actor, struct.pack('<50i', *a))
                h.w32(ctrl + 0x84, 2)
                h.write(ctrl + 0x88, struct.pack('<f', 7.25))
                h.write(ctrl + 0x94, struct.pack('<f', 1.5))
                h.w8(ctrl + 0x1a, 1)
                freq, ticks = (2 if variant%2 else 4), variant%4
                queue = [cmd, 0x25, 0, 0x29, 0, 0]
                h.write(packet, bytes([0x68, 8, freq, 0, len(queue)] + queue))
                h.write(result, bytes(80))
                h.w32(result + 8, 10)
                h.call('_ZN10FieldClass10MoveScriptEPcPi', field, packet, result)
                assert not h.calls and not h.null_hits, (cmd, dx, dy, variant, h.call_names(), h.null_hits)
                for _ in range(ticks):
                    h.call('_ZN10FieldClass14MoveCharaEventEPi', field, actor)
                    assert not h.calls and not h.null_hits, (cmd, dx, dy, variant, h.call_names(), h.null_hits)
                out = struct.unpack('<50i', h.read(actor, 200))
                seq = h.r32(ctrl + 0x84, True)
                phase, = struct.unpack('<f', h.read(ctrl + 0x88, 4))
                rate, = struct.unpack('<f', h.read(ctrl + 0x94, 4))
                rows.append([4+dx, 4+dy, freq, ticks, cmd, *a, *out, seq, phase, rate])
    payload = ('SERAPH_RELATIVE_ACTOR_ARM_V1\n' + ' '.join(map(str,c)) + '\n' +
               ' '.join(map(str,t)) + '\n' + '\n'.join(' '.join(map(str,r)) for r in rows) + '\n').encode()
    return payload, len(rows)


def main():
    root = R.parent / 'Python'
    evidence = []
    for path in ('tools/arm_harness.py', 'docs/formats/events.md', 'ffd/field/select.py',
                 'ffd/events/android.py', 'ffd/maps/mobile.py', 'docs/development/contract_ffseraph_event_vm.md'):
        raw = git(root,'show',f'{ORACLE}:{path}')
        assert (root/path).read_bytes().replace(b'\r\n',b'\n') == raw.replace(b'\r\n',b'\n'), path
        evidence.append(dict(path=path, git_sha256=sha(raw)))
    source = R.parent/'Decomp/Functions/libjniproxy_c.c'
    source_hash = sha(source.read_bytes())
    assert source_hash == '9e58d36a1f5586ef8d26b50580f9262c81db51e9d9461ea0d35dc221069c8d12'
    binary = R.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
    assert sha(binary.read_bytes()) == BINARY
    sys.path[:0] = [str(root), str(root/'tools'), str(R/'build/arm-oracle-deps')]
    coverage = census(R.parent/'Android/proper_obb')
    write(R/'reports/lux-reunion-actor-census-161.json', coverage)
    payload, cases = native(binary)
    target = R/'tests/fixtures/relative_actor_arm_161.txt'
    target.write_bytes(payload)
    write(R/'reports/lux-reunion-authority-161.json', dict(
        oracle_commit=ORACLE, evidence=evidence, decompile_sha256=source_hash, binary_sha256=BINARY,
        fixture_sha256=sha(payload), arm_queue_contexts=cases, commands=list(COMMANDS),
        scope='Native MoveScript(0x68) and up to three MoveCharaEvent ticks on synthetic flat geometry',
        reason_for_capture='FFOracle names the relative commands and delegates full queue execution to original code.',
        genuine_re_blockers_for_this_scope=[]))
    print(cases,{k:v for k,v in coverage.items() if k!='sites'})


if __name__ == '__main__':
    main()
