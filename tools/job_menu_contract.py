"""Project the pinned ARM Job vectors onto Seraph's native job and keyboard owners."""
from collections import Counter
import json
import struct
import sys

sys.dont_write_bytecode = True
from ability_menu_contract import ORACLE, R, SOURCE, encode, git, sha, write


def main():
    root = R.parent / 'Python'
    paths = [SOURCE, 'ffd/menus/ability.py', 'ffd/menus/ability_vectors.py', 'ffd/menus/use.py',
             'ffd/menus/equip.py', 'docs/formats/ability_job.md', 'docs/formats/equipment.md',
             'docs/formats/job_progression.md']
    evidence = []
    for path in paths:
        data = git(root, 'show', f'{ORACLE}:{path}')
        assert (root / path).read_bytes().replace(b'\r\n', b'\n') == data.replace(b'\r\n', b'\n'), path
        evidence.append(dict(path=path, git_sha256=sha(data)))
    sys.path.insert(0, str(root))
    from ffd.menus import ability as A, ability_vectors as V, equip as E, use as U

    def image(w, id):
        m = w.m(id)
        return bytes(w.gc[m:m + A.MEMBER_SIZE]).hex()

    def stats(w, id):
        m = w.m(id)
        return [E._i32(w.gc, m + base + 4*i) for base in (A.M_BASE, A.M_STATS) for i in range(7)]

    def menu(w, words):
        return [[offset, w.menu32(offset)] for offset in words]

    def levels(w):
        rows = []
        for i in range(99):
            hp, mp, stat = struct.unpack_from('>hhB', w.levels, 9*i+2)
            exp = 0 if i == 0 else struct.unpack_from('>i', w.levels, 9*i+7)[0]
            rows.append([hp, mp, stat, exp])
        return rows

    rows, exclusions = [], Counter()
    for index, case in enumerate(json.loads((root / SOURCE).read_bytes())['cases']):
        kind, args = case['case'], case['args']
        if kind not in ('jobstatus', 'changejob', 'joblist', 'jobfunc', 'open'):
            continue
        if kind == 'open' and args['mode'] != 1:
            continue
        ok, problems = V.replay(case)
        assert ok, (index, problems)
        w = V.decode_world(case['state'])
        after, _ = V.run(case)
        party = [w.party_member(i) for i in range(8)]
        pos = w.menu32(A.MN_PARTY)
        id = args['chara'] if 'chara' in args else party[pos]
        m = w.m(id)
        native = kind in ('jobstatus', 'changejob')
        job = args['job'] if kind=='changejob' else w.gc[m+A.M_JOB]
        count = E._i32(w.gc, A.JOB_COUNT)
        loaded_jobs = len(w.jobs)//A.JOB_SIZE
        learned = int.from_bytes(w.gc[A.LEARNED_JOBS:A.LEARNED_JOBS+3], 'little')
        if native:
            if kind=='changejob' and (not args['unequip'] or job>=20):
                exclusions['changejob outside field owner'] += 1
                continue
            uses_levels = lambda j: w.job8(j, A.J_AP)&1
            regrant = kind=='changejob' or args.get('init')
            scanned = {job} | ({j for j in range(min(loaded_jobs,20)) if learned & (1<<j)} if regrant else set())
            if any(uses_levels(j) and A._s8(w.gc,m+A.M_JOB_LV+j)>20 for j in scanned) or w.slots(after.m(id))>6:
                exclusions['job status outside retail member domain'] += 1
                continue
        words = (0x14,0x24,0x28,0x2c,0x38,0x40,0x44,0x74,0x3c0,0x6c8,0xbe8)
        if kind == 'jobfunc':
            phase = w.menu32(A.MN_STATE)
            cur, n = w.menu32(A.MN_CUR), w.menu32(A.MN_JOBS_N)
            switch = args['repeat']&(A.K_PREV|A.K_NEXT)
            is_preview = phase == 1 and after.menu32(A.MN_STATE) == 2
            if (w.menu32(A.MN_TAP) not in (0,-1) or args['icon']>=0 or args['slide'] or args['touch'] or w.menu32(A.MN_SWIPE)
                or phase not in (0,1,2,10) or (phase!=0 and not 0<=cur<n)
                or (switch and (pos>=5 or any(j>=0 for j in party[5:])))
                or (phase==2 and any(j>=0 for j in party[5:]))
                or w.menu32(A.MN_JOB_MODE) not in (0,1) or is_preview
                or (phase==2 and args['trigger']&A.K_OK)
                or (phase==0 and not n and after.menu32(A.MN_STATE)==1)):
                exclusions['jobfunc outside keyboard projection'] += 1
                continue
        defs = [[w.job8(j,A.J_SIDE),w.job8(j,A.J_AP),w.job8(j,A.J_ORDER),w.job8(j,A.J_SLOTS),
                 [w.job8(j,A.J_GROWTH+k) for k in range(7)], [w.job8(j,A.J_INNATE+k) for k in range(6)],
                 [[w.job8(j,A.J_LEARN_KIND+k),w.job16(j,A.J_LEARN_ID+2*k)] for k in range(20)]]
                for j in range(loaded_jobs if native else count)]
        data = dict(index=index,kind=kind,args=args,id=id,jobs=defs,learned=learned,
                    party=party, before=image(w,id),after=image(after,id))
        if native:
            before_equip, after_equip = [], []
            start = V.decode_world(case['state'])
            equip = start.member_equip_status
            def capture(chara):
                before_equip.append(stats(start,chara))
                equip(chara)
                after_equip.append(stats(start,chara))
            start.member_equip_status = capture
            V.CALLS[kind][2](start,args)
            ids = {0,*[w.slot(id,k) for k in range(5)]}
            ability_n = len(w.abilities)//A.ABIL_SIZE
            data.update(levels=levels(w),equip_stats=before_equip,equip_after_stats=after_equip,
                        abilities=[[w.ab8(a,o) for o in (A.A_CATEGORY,A.A_PRIORITY,A.A_FLAGS)] for a in range(ability_n)],
                        categories=[w.g8(a,U.G_CAT) for a in range(256)],
                        links=[list(pair) for pair in U._links(w)],shared_magic=bytes(w.gc[U.BAG_MAGIC+32*w.bag():U.BAG_MAGIC+32*w.bag()+32]).hex(),
                        shared_abilities=bytes(w.gc[U.BAG_ABIL+16*w.bag():U.BAG_ABIL+16*w.bag()+16]).hex(),
                        items=[[i,w.gc[E.ITEMS+E.ITEM_SIZE*i+E.I_TYPE],w.count(i),after.count(i)] for i in sorted(ids)],
                        bag_slots=[w.bag_slot(i) for i in range(640)],
                        after_bag_slots=[after.bag_slot(i) for i in range(640)])
        else:
            if kind=='joblist':
                words=(0x74,0x3c0,0x3c4)
            elif kind=='open':
                words=(0x24,0x28,0x38,0x40,0x74,0x3c0,0x3c4,0xbe4,0xbe8)
            n = max(w.menu32(A.MN_JOBS_N),after.menu32(A.MN_JOBS_N))
            words=(*words,*(0x370+4*k for k in range(n)))
            data.update(menu=menu(w,words),after_menu=menu(after,words),
                        members=[image(w,c) if c>=0 else None for c in party],
                        after_members=[image(after,c) if c>=0 else None for c in party],
                        dialog=w.dialog_result,se=[h[1] for h in case['expect']['hooks'] if h[0]=='SE'])
        rows.append(data)
    target=R/'tests/fixtures/job_menu_oracle_160.fov'
    target.write_bytes(b'FOV1'+encode(rows))
    counts=dict(Counter(r['kind'] for r in rows))
    write(R/'reports/job-menu-authority-160.json',dict(
        oracle_commit=ORACLE, evidence=evidence, original_binary_sha256='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e',
        cases=counts, exclusions=dict(exclusions), fixture_sha256=sha(target.read_bytes()), new_original_executions=0))
    print(sum(counts.values()),counts,dict(exclusions))


if __name__=='__main__':
    main()
