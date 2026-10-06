"""Frozen FFOracle model projections, not newly executed ARM vectors.

Only existing cparam/weapon records affect the conformance inventory. These
full-image projections test isolated derivation and source-composed scene entry.
The reference modules come from the committed checkpoint, never sibling files.
"""
from pathlib import Path
import hashlib
import importlib
import json
import random
import struct
import subprocess
import sys
import types
from import_oracle_vectors import encode

ROOT = Path(__file__).resolve().parents[1]
COMMIT = '35d1207868f7ef3b072d0d529b5b08a56b4bdb96'


def main():
    snapshot = ROOT / 'build/battle-actors-0.13.0'
    files = []
    for name in ('ffd/battle/actor.py', 'ffd/battle/cint.py', 'ffd/battle/derive.py',
                 'ffd/battle/status.py', 'ffd/battle/magic.py', 'ffd/battle/physical.py',
                 'tools/battle_oracle.py'):
        raw = subprocess.check_output(['git', '-C', str(ROOT.parent / 'Python'), 'show', COMMIT + ':' + name])
        path = snapshot / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(raw)
        files.append(dict(source=name, sha256=hashlib.sha256(raw).hexdigest(), bytes=len(raw)))
    # Do not put the sibling on sys.path. Only these frozen package paths exist.
    for name in ('ffd', 'ffd.battle'):
        package = types.ModuleType(name)
        package.__path__ = [str(snapshot / name.replace('.', '/'))]
        sys.modules[name] = package
    A = importlib.import_module('ffd.battle.actor')
    D = importlib.import_module('ffd.battle.derive')
    M = importlib.import_module('ffd.battle.magic')
    S = importlib.import_module('ffd.battle.status')
    r = random.Random(20261006)
    rows = []

    def raw(n):
        return bytes(r.randrange(256) for _ in range(n))

    def add(kind, actor, fn, **extra):
        before = actor.bytes()
        fn()
        after = actor.bytes()
        if kind in ('member', 'player'):
            # MEMBER_STATUS pointer is represented by a native persistent handle.
            after = after[:8] + bytes(8) + after[16:]
        rows.append(dict(kind=kind, actor=before.hex(), expect=after.hex(), **extra))

    for n in range(72):
        a = A.Btlact(bytes([n * 17 & 255]) * 0x840 if n < 16 else raw(0x840))
        add('init', a, lambda: D.btlact_init(a))
    for n in range(64):
        m = A.Member(raw(0x4c4))
        a = A.Btlact(raw(0x840))
        add('member', a, lambda: D.member_to_btlact(a, m, n), member=m.bytes().hex(), id=n)
    for n in range(64):
        m = A.Member(raw(0x4c4))
        m.b[0x33] = (0, 1, 31)[n % 3]
        items = {}
        for item_id in range(4):
            it = A.Item(raw(0x60))
            it.b[0x10] = (0, 1, 15, 16, 24, 25, 255)[(n + item_id) % 7]
            items[item_id] = it
        a = A.Btlact(raw(0x840))
        a.side = n & 1
        a.member = m
        bt = A.Battle(items=items)
        hands = [n % 4, n // 4 % 4]
        add('hands', a, lambda: D.btl_equip_param(bt, a, hands),
            member=m.bytes().hex(), items={str(k):v.bytes().hex() for k,v in items.items()}, hands=hands)
    for n in range(64):
        mon = A.Monster(raw(0x50))
        mon.hp = r.randrange(-100, 60000)
        a = A.Btlact(raw(0x840))
        draws = [r.getrandbits(32)]
        bt = A.Battle(A.Rng(draws))
        add('enemy', a, lambda: D.enemy_to_btlact(bt, a, mon, n),
            monster=mon.bytes().hex(), id=n, rand=draws)
        rows[-1]['rand_used'] = bt.rng.pos
    for n in range(64):
        m = A.Member(raw(0x4c4))
        m.put(0x4e, 1, 'i16'); m.put(0x50, 0, 'i16')
        a = A.Btlact(raw(0x840))
        items = {0:A.Item(), 1:A.Item()}
        items[1].b[0x10] = 5
        bt = A.Battle(items=items)
        bt.time_unit = r.randrange(1, 200)
        bt.atb_base = r.randrange(1, 100)
        add('player', a, lambda: D.player_to_btlact(bt, a, m, n),
            member=m.bytes().hex(), id=n, time_unit=bt.time_unit, atb_base=bt.atb_base,
            items={str(k):v.bytes().hex() for k,v in items.items()})
        rows[-1]['hooks'] = [list(h) for h in bt.hooks]
    for n in range(64):
        a = A.Btlact(raw(0x840))
        for off in (0x28,0x3c,0x40,0x44,0x48,0x4c,0x68,0x138,0x208,0x210,0x218,0x240,0x244,0x248,0x24c,0x250):
            a.set32(off, r.randrange(-1000, 2000))
        a.side = n & 1
        bt = A.Battle()
        bt.side_mod = [[r.randrange(-100, 200) for _ in range(6)] for _ in range(2)]
        params = [[i,k,M.get_character_param(bt,a,i,k)] for i in (-1,0,4,5,6,12) for k in range(-1,9)]
        rows.append(dict(kind='params', actor=a.bytes().hex(), side=bt.side_mod, params=params))
    # SceneInit prefix is source composition; no whole-routine ARM claim.
    for count in (0,1,4,5):
        before = raw(0x8bc8)
        image = bytearray(before)
        def put(off, value, fmt='<I'):
            struct.pack_into(fmt, image, off, value)
        def clear(lo, hi):
            image[lo:hi] = bytes(hi-lo)
        put(0x6ce8, 0); put(0x7fe8, 0, '<Q'); put(0x8bb0, 3); put(0x8058, 0, '<Q')
        for slot in range(13):
            offset = 0x1a8 + 0x840 * slot
            a = A.Btlact(image[offset:offset+0x840])
            D.btlact_init(a)
            a.party_slot = slot
            image[offset:offset+0x840] = a.bytes()
            for base in (0x7ff0,0x8060,0x80c8):
                put(base+slot*8, 0, '<Q')
        put(0x6d78, 0); clear(0x6d80,0x6d80+count*8)
        clear(0x7f80,0x7fe8)
        for off in (0x28,0x30,0x48):
            put(off, 0, '<Q')
        clear(0x7e9c,0x7f0c); clear(0x7f10,0x7f7c)
        rows.append(dict(kind='scene_prefix', battle=before.hex(), expect=image.hex(), party_slots=count))
    fixture = ROOT / 'tests/fixtures/battle_actor_model.fov'
    fixture.write_bytes(b'FOV1' + encode(dict(authority=COMMIT, evidence='Frozen model projections; SceneInit prefix source-composed', cases=rows)))
    manifest = dict(version='0.13.0', commit=COMMIT, source_snapshot='build/battle-actors-0.13.0',
        policy='Additive frozen actor models; all existing expected outputs/imports unchanged.', files=files,
        projection=dict(source='tests/fixtures/battle_actor_model.fov', sha256=hashlib.sha256(fixture.read_bytes()).hexdigest(), cases=len(rows),
            evidence='FFOracle executable-model projections, not new original ARM execution or whole InitBtl verification'))
    (ROOT / 'reports/battle-actors-source-manifest.json').write_bytes((json.dumps(manifest, indent=2)+'\n').encode('utf-8'))
    print('Frozen model projections:', len(rows), 'fixture bytes:', fixture.stat().st_size)


if __name__ == '__main__':
    main()
