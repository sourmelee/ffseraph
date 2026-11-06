"""Project verified Android ARM ability vectors onto Seraph's keyboard owners."""
from collections import Counter
import json
import sys

sys.dont_write_bytecode = True
from battle_capability_census import R, git, sha, write
from import_oracle_vectors import encode

ORACLE = '10d02645de06db1880a7a95488c8aeeff42ece88'
SOURCE = 'tests/fixtures/menu_ability_vectors.json'
MENU_WORDS = (0x14, 0x28, 0x2c, 0x38, 0x3c, 0x40, 0x2d0, 0x3d0, 0xbe8)


def main():
    root = R.parent / 'Python'
    paths = [SOURCE, 'ffd/menus/ability.py', 'ffd/menus/ability_vectors.py',
             'ffd/menus/equip.py', 'ffd/menus/use.py', 'docs/formats/ability_job.md',
             'docs/development/contract_ability_job.md', 'docs/formats/job_progression.md']
    evidence = []
    for path in paths:
        original = git(root, 'show', f'{ORACLE}:{path}')
        assert (root / path).read_bytes().replace(b'\r\n', b'\n') == original.replace(b'\r\n', b'\n'), path
        evidence.append(dict(path=path, git_sha256=sha(original)))

    sys.path.insert(0, str(root))
    from ffd.menus import ability as A, ability_vectors as V, equip as E, use as U

    def selected(w):
        return [E._i32(w.gc, A.SEL_LIST + 4 * i) for i in range(E._i32(w.gc, A.SEL_LIST_N))]

    def checks(w):
        return [E._u32(w.gc, A.SET_CHECK + 4 * i) for i in range(4)]

    def member(w, chara):
        m = w.m(chara)
        return dict(cells=[w.cell(m, i) for i in range(6)], capacity=w.slots(m),
                    innate=[E._s16(w.gc, m + A.M_INNATE + 2 * i) for i in range(w.innate_n(m))],
                    personal=bytes(w.gc[m + U.M_ABIL_BITS:m + U.M_ABIL_BITS + 16]).hex(),
                    job=w.gc[m + A.M_JOB], equip=w.gc[m + A.M_FLAGS],
                    gear=[w.slot(chara, i) for i in range(5)])

    def screen(w, after, kind, args):
        pos = w.menu32(A.MN_PARTY)
        party = [w.party_member(i) for i in range(8)]
        if not 0 <= pos < 8 or party[pos] < 0:
            return False
        if w.gc[A.MENU_FLAGS] & 3 or w.menu32(A.MN_FOLLOW) == 2:
            return False
        if kind == 'open':
            return True
        if args['repeat'] & (E.K_PREV | E.K_NEXT) and (pos >= 5 or any(i >= 0 for i in party[5:])):
            return False
        if any(args[k] for k in ('touch', 'slide', 'dialog')) or args['icon'] >= 0:
            return False
        if w.menu32(A.MN_TAP) not in (0, -1) or w.menu32(A.MN_STATE) not in (0, 1, 0x14, 0x15):
            return False
        # Equip entry and its model/stat call sequence are checked in the real
        # engine separately. This projection isolates the Ability screen.
        if after.menu32(A.MN_MODE) == 5:
            return False
        if w.menu32(A.MN_STATE) in (1, 0x15):
            m = w.m(party[pos])
            cell = w.menu32(A.MN_CUR) - w.innate_n(m)
            if not 0 <= cell < w.slots(m) or w.cell(m, cell) < 0:
                return False
        return True

    def screen_state(w, party):
        gear = {item for c in party if c >= 0 for item in member(w, c)['gear'] if item > 0}
        return dict(menu=[[offset, w.menu32(offset)] for offset in MENU_WORDS],
                    party=party, members=[member(w, c) if c >= 0 else None for c in party],
                    bag=[[item, w.count(item)] for item in sorted(gear)])

    kinds = {'setslot', 'addslot', 'release', 'fits', 'upper', 'initslot', 'sellist', 'sortlist',
             'setcheck', 'menulist', 'abilityfunc', 'open'}
    records, excluded = [], Counter()
    for index, case in enumerate(json.loads((root / SOURCE).read_bytes())['cases']):
        kind, args = case['case'], case['args']
        if kind not in kinds or (kind == 'open' and args['mode'] != 2):
            continue
        ok, problems = V.replay(case)
        assert ok, (index, problems)
        w = V.decode_world(case['state'])
        after, ret = V.run(case)
        if kind in ('release', 'upper') and not 0 <= args['cell'] < w.slots(w.m(args['chara'])):
            excluded[f'{kind} outside active cells'] += 1
            continue
        if kind == 'addslot' and args['aid'] < 0:
            excluded['addslot invalid ID'] += 1
            continue
        ability_fields = (0x10, 0x14, 0x15, 0x16, 0x22, 0x24, 0x29, 0x2a)
        abilities = [[w.ab8(i, off) for off in ability_fields] for i in range(w.n_abilities())]
        jobs = [[w.job8(i, A.J_INNATE + k) for k in range(6)] +
                [x for k in range(20) for x in (w.job8(i, A.J_LEARN_KIND + k), w.job16(i, A.J_LEARN_ID + 2*k))]
                for i in range(20)] if kind in ('sortlist', 'initslot', 'menulist', 'abilityfunc', 'open') else []
        row = dict(index=index, kind=kind, args=args, defs=abilities, jobs=jobs, ret=ret,
                   selected=selected(w), expected_selected=selected(after), checks=checks(w),
                   expected_checks=checks(after), shared=bytes(w.gc[U.BAG_ABIL+16*w.bag():U.BAG_ABIL+16*w.bag()+16]).hex())
        if kind in ('open', 'abilityfunc'):
            if not screen(w, after, kind, args):
                excluded[f'{kind} outside direct keyboard scope'] += 1
                continue
            party = [w.party_member(i) for i in range(8)]
            row.update(before=screen_state(w, party), after=screen_state(after, party),
                       se=[h[1] for h in case['expect']['hooks'] if h[0] == 'SE'])
        else:
            c = args['chara']
            row.update(before=member(w, c), after=member(after, c),
                       menu=[[offset, w.menu32(offset)] for offset in MENU_WORDS],
                       expected_menu=[[offset, after.menu32(offset)] for offset in MENU_WORDS])
        records.append(row)
    target = R / 'tests/fixtures/ability_menu_oracle_159.fov'
    target.write_bytes(b'FOV1' + encode(records))
    counts = Counter(row['kind'] for row in records)
    write(R / 'reports/ability-menu-authority-159.json', dict(
        oracle_commit=ORACLE, evidence=evidence, source_binary_sha256='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e',
        projected_cases=dict(counts), projection_exclusions=dict(excluded), fixture_sha256=sha(target.read_bytes()),
        new_original_executions=0, global_pins_moved=False,
        genuine_re_blockers_for_keyboard_scope=[]))
    print(sum(counts.values()), dict(counts), dict(excluded))


if __name__ == '__main__':
    main()
