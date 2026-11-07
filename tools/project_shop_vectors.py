"""Project FFOracle's original ARM shop vectors onto the desktop keyboard shop."""
import hashlib
import json
from pathlib import Path
import sys

from import_oracle_vectors import encode

ROOT = Path(__file__).resolve().parents[1]
ORACLE = ROOT.parent / 'Python'
SOURCE = ORACLE / 'tests/fixtures/shop_oracle_vectors.json'
SOURCE_SHA = 'dc53412703fee542d62180b8ba3aaa8267fedf441d60b2b93a10af3489a571d7'
OK, BACK = 0x100020, 0x400000


def project(cases):
    from ffd.shops.vectors import decode

    out = []
    for index, vector in enumerate(cases):
        kind, args, expected = (vector[k] for k in ('case', 'args', 'expect'))
        economy, menu = decode(vector['state'])
        if kind == 'scriptshop':
            shop = expected['shop']
            if shop[1] > 64:
                continue  # The synthetic parser test exceeds the shop's real array.
            data = dict(packet=args['block'], magic=shop[0], title=shop[2], ids=shop[5][:shop[1]])
        elif kind == 'sellprice':
            item = economy.item(args['id'])
            data = dict(price=item.price, flags=item.flags, result=expected['ret'])
        elif kind == 'itemnum':
            repeat = args['R'] | {0x193: 0x40040, 0x194: 0x10010}.get(args['hold'], 0)
            data = dict(quantity=args['n'], limit=args['limit'], repeat=repeat, result=expected['ret'])
        else:
            data = project_step(kind, args, expected, economy, menu)
            if data is None:
                continue
        out.append(dict(index=index, kind=kind, **data))
    return out


def project_step(kind, args, expected, economy, menu):
    phases = {'buyselect': 0, 'buyitem': 2, 'buymagic': 3, 'sellitem': 7, 'sellcomplete': 8}
    if kind not in phases or kind == 'sellcomplete' and menu.timer < 0:
        return None
    repeat = args.get('R', 0)
    trigger = args.get('T', 0)
    tap, hold = args.get('tap', 0), args.get('hold', 0)
    if kind == 'buyselect':
        if tap not in (0, 0x186, 20000 + menu.cursor):
            return None
        if tap == 20000 + menu.cursor:
            trigger |= OK
    elif tap not in (0, 0x195, 0x186):
        return None
    elif tap == 0x195:
        trigger |= OK
    if tap == 0x186:
        trigger |= BACK
    if hold in (0x193, 0x194) and kind in ('buyitem', 'sellitem'):
        repeat |= {0x193: 0x40040, 0x194: 0x10010}[hold]

    offers = economy.shop_ids[:economy.shop_count]
    rows = offers if kind == 'buyselect' else [menu.item]
    cursor = menu.cursor if kind == 'buyselect' else 0
    magic = economy.shop_type if kind == 'buyselect' else int(kind == 'buymagic')
    if not rows or any(not 0 < item < (256 if magic else 640) for item in rows):
        return None
    # Leaf vectors call the routine directly with arbitrary MenuClass fields.
    # The desktop dispatcher selects the corresponding phase explicitly.
    before = dict(phase=phases[kind], cursor=cursor, quantity=menu.qty, total=menu.total)
    for offset, change in expected['menu']:
        data = bytes.fromhex(change)
        menu.b[offset:offset+len(data)] = data
    sounds = [h[1] for h in expected['hooks'] if h[0] == 'SoundCtrlClass::ReserveSE']
    names = [h[0] for h in expected['hooks']]
    phase = before['phase']
    if kind == 'sellcomplete':
        phase = 0 if 'MenuClass::ShopInitInternal' in names else 6
    elif 'MenuClass::ResetWidget' in names:
        phase = {'buyselect': 3 if magic else 2, 'buyitem': 4 if 4 in sounds else 0,
                 'buymagic': 5 if 4 in sounds else 0, 'sellitem': 8 if 4 in sounds else 6}[kind]
    items = [[id, item.price, item.type, item.flags] for id, item in economy.items.items()]
    spells = [[id, spell.price] for id, spell in economy.magic.items()]
    return dict(
        before=before, after=dict(phase=phase, cursor=menu.cursor if kind == 'buyselect' else 0,
                                  quantity=menu.qty, total=menu.total),
        side=economy.side, money=economy.money, items=items, spells=spells, offers=offers, rows=rows, magic=magic,
        counts=[[i, q] for i, q in economy.counts.items()], bag=[[i, id] for i, id in enumerate(economy.bag) if id],
        shared=economy.bag_magic.get(economy.side, bytes(32)).hex(),
        expected_money=expected['money'], expected_counts=[[int(i), q] for i, q in expected['counts'].items()],
        expected_bag=expected['bag'], expected_shared=expected['bag_magic'].get(str(economy.side), '00'*32),
        trigger=trigger, repeat=repeat, closed=expected['ret'], sounds=sounds)


def main():
    raw = SOURCE.read_bytes()
    assert hashlib.sha256(raw).hexdigest() == SOURCE_SHA
    sys.path.insert(0, str(ORACLE))
    doc = json.loads(raw)
    cases = project(doc['cases'])
    payload = b'FOV1' + encode(dict(authority_sha256=SOURCE_SHA, cases=cases))
    (ROOT / 'tests/fixtures/shop_oracle_170.fov').write_bytes(payload)
    print(len(cases), 'shop projections', hashlib.sha256(payload).hexdigest())


if __name__ == '__main__':
    main()
