"""Reviewed impact ranking, with counts derived from the full capability census."""
import json
import sys
sys.dont_write_bytecode=True
from battle_capability_census import R, load, write

def main():
    d=load(R/'reports/battle-capability-census.json')
    blocked={m['id'] for m in d['magic'] if m['learned_survey'] and not m['admitted_learned']}
    targets=[s for s in d['scripts'] if any(p['boundary_class']=='target-selection' for p in s['probes'])]
    linked=sorted({i for s in targets for i in s['magic_references']})
    learned=sorted(set(linked)&blocked)
    def deps(label):
        rows=[s for s in d['scripts'] if label in s['capability_dependencies']]
        return dict(distinct_script_uses=len(rows),bank0_uses=sum(s['bank']==0 for s in rows),
            blocked_learned_dependencies=sorted({i for s in rows for i in s['magic_references']} & blocked))
    ranks=[
        dict(rank=1,capability='Generic BSC target selection and saved-target ownership',recommended=True,
            impact=dict(first_boundary_scripts=len(targets),bank0_first_boundary_scripts=sum(s['bank']==0 for s in targets),
                bank1_first_boundary_scripts=sum(s['bank']==1 for s in targets),linked_magic_records=linked,blocked_learned_dependencies=learned,
                guaranteed_new_admissions=0),risk='moderate',authority='ARM whole-action AI + pure VM + targeting models; already in frozen gameplay authority',
            reason='Largest observed shared frontier; reused by enemy turns, counters, death hooks and bank-1 commands. Exact existing source provides generic owner, so avoid another script-specific service switch.'),
        dict(rank=2,capability='Generic BSC ATTACK execution and damage/apply phases',recommended=False,
            impact=deps('generic-bsc-attack-owner'),risk='moderate-high',authority='script_attack.py subops0..5; bscatk/tnphys/tnmagic/tacast vectors and corpus-attack',
            reason='High gameplay leverage, including monster scripts, but target owner is a prerequisite; do not treat all opcode uses as newly passing records.'),
        dict(rank=3,capability='Generic nested command / weapon-child action owner',recommended=False,
            impact=deps('nested-command-action-owner'),risk='moderate-high',authority='action.py and bsc_exec.py action request/yield/resume',
            reason='Completes command families instead of individual physical abilities; modifiers, saved targets and event parameters must retain original stack/sequence ownership. Static uses include already-supported ordinary AI actions.'),
        dict(rank=4,capability='Direct magic resolution / status application integration',recommended=False,
            impact=dict(blocked_learned_dependencies=sorted(d['failure_groups']['direct-resolution-family-integration']['ids']+d['failure_groups']['status-application-family']['ids'])),
            risk='moderate',authority='magic.py and status.py; known formulas/status contracts',
            reason='23 learned records, but a low-risk admission-by-category change alone would hide effect, payment and status differences. Valuable after the action backbone and a story checkpoint.'),
        dict(rank=5,capability='Sustained song / dance field-parameter owner',recommended=False,
            impact=dict(blocked_learned_dependencies=[m['id'] for m in d['magic'] if m['id'] in blocked and m['category'] in (10,11)],direct_records=15,script_dependent_records=5),
            risk='moderate',authority='status.calc_battle_field_param; battle_resolution section8.13',
            reason='20 family records use repeated/timed/interruption behavior, not 20 unrelated spell implementations. Fewer immediate enemy-AI first boundaries than targeting.'),
        dict(rank=6,capability='Elemental resistance / weapon enchantment status modes',recommended=False,
            impact=dict(blocked_learned_dependencies=d['failure_groups']['elemental-resistance-status']['ids']+d['failure_groups']['weapon-element-enchantment']['ids']),
            risk='moderate',authority='magic.py HP modes4/5 and stat/element derivation',
            reason='16 records form two coherent mode families. Good bounded later work; raw count does not outweigh generic AI targeting.'),
        dict(rank=7,capability='Fusion execution',recommended=False,impact=dict(newly_unlocked_count=None),
            risk='high integration',authority='fusion.py and action_oracle_fusion_vectors.json',
            reason='Strong existing authority; F-Ability admission and native Fusion execution are separate metrics. Requires command/action/menu/learning integration, so current entry census cannot assign a credible unlock count.'),
    ]
    next_batch=dict(name=ranks[0]['capability'],
        scope=['Port original BSC_SetTarget mode dispatch at the generic native adapter boundary, including preset/self/previous/last-attacker/copy-action selectors.',
            'Preserve target mask/filter/order, last/preset pointers, selected-vs-owner distinction and original random draw ordering.',
            'Share existing target-save/load semantics through an explicit target-list owner; preserve nine saved lists and thirteen target slots.',
            'Keep existing script-specific ATTACK/command/presentation guards; never automatically enable later capabilities just because TARGET now succeeds.'],
        oracle=['ffd/battle/bsc_exec.py:_selector/BSC_SetTarget dispatch','ffd/battle/auto.py:set_atk_target_buf',
            'ffd/battle/physical.py:set_target','ffd/bsc/vm.py','tests/fixtures/action_oracle_ai_vectors.json',
            'tests/fixtures/bsc_vm_vectors.json','tests/fixtures/battle_oracle_vectors.json'],
        seraph=['src/battle_action_request.cpp/.h','src/battle_script_runtime.cpp','src/battle_script_revival.cpp/.h',
            'src/battle_script.cpp','src/field_story.cpp (target-list service binding only)', 'tools/battle_capability_probe.cpp and whole-corpus classifier'],
        regression_specimens=[dict(kind='magic',id=147,name='Precise Shot',purpose='Preset target + nested weapon child; later child dependencies remain explicit'),
            dict(kind='magic',id=137,name='Burning Slash',purpose='Preset target and saved-list composition; exercise selected/owner distinction'),
            dict(kind='magic',id=202,name='Mega Raise',purpose='Existing dead-party target/revive regression'),
            dict(kind='command',id=22,name='Jump',purpose='Existing takeoff preset and delayed command; command23 landing preserved'),
            dict(kind='magic',id=162,name='Boost Jump',purpose='Existing self/preset and command45 landing regression'),
            dict(kind='bank0',id=48,name='Opening enemy',purpose='Existing random-party story regression')],
        proof=['Consume pinned target/AI/VM vectors; no new original captures unless an actual contradiction is found.',
            'Target matrices: absent/invalid selection, empty targets, dead/Stone/off-field targets, both sides, self exclusions, weighted/decoy RNG, all modes and saved-list boundary indices.',
            'One deep journalled family proof: selection/cancel, one resource payment, nested action yield/resume, no extra sibling payment, deterministic checkpoint replay, results and field return.',
            'Read-only render/target-order evidence for representative list ordering; preserve every historical expected output.',
            'Rerun full corpus; group records newly crossing the boundary. Admission requires downstream conformance too, not mere entry success.'],
        expected_unlock='266 observed script target frontiers (125 bank0, 141 bank1); 136 linked magic records, of which 72 are currently blocked learned IDs. No complete new spell or specific boss is promised by targeting alone.',
        story_cadence='One bounded targeting milestone, then return immediately to Castle Lux exploration and diagnose the next real story boundary. Do not queue another battle batch just to raise admission count.')
    result=dict(baseline=d['baseline'],ranking=ranks,next_batch=next_batch,
        methodology='Observed first boundaries outrank speculative raw uses; enemy AI and architectural reuse outrank isolated cosmetic counts. Risk/authority/value judgments are reviewed prose, not invented numerical completion scores.')
    write(R/'reports/battle-capability-priorities.json',result)
    lines=['# Battle capability priorities — 2026-10-30','',result['methodology'],'',
        '| Rank | Capability | Impact | Risk | Why |','|---:|---|---|---|---|']
    for row in ranks:
        impact=row['impact']
        counts=(f'{impact["first_boundary_scripts"]} observed script frontiers; 125 bank0 / 141 bank1; 72 blocked learned dependencies' if row['rank']==1 else
            f'{impact["distinct_script_uses"]} static script uses; {len(impact["blocked_learned_dependencies"])} blocked learned dependencies' if 'distinct_script_uses'in impact else
            f'{len(impact["blocked_learned_dependencies"])} blocked learned records' if 'blocked_learned_dependencies'in impact else 'Unlock count not established')
        lines.append(f'| {row["rank"]} | {row["capability"]} | {counts} | {row["risk"]} | {row["reason"]} |')
    lines+=['','Static dependencies overlap and include implemented paths; counts must not be added or advertised as guaranteed admissions. No story-critical boss count is established by this census.','',
        '## One next batch only','',next_batch['expected_unlock'],'',next_batch['story_cadence'],'','### Scope','']
    lines+=['- '+s for s in next_batch['scope']]
    for title,key in [('Oracle authority','oracle'),('Seraph components','seraph'),('Evidence required','proof')]:
        lines+=['','### '+title,'']+['- '+s for s in next_batch[key]]
    lines+=['','### Regression specimens','']+['- '+f'{s["kind"]} {s["id"]} — {s["name"]}: {s["purpose"]}.' for s in next_batch['regression_specimens']]
    lines+=['','TARGET alone does not authorize admission of all 72 dependent learned abilities. The existing magic-family guard and subsequent op/service gaps remain real; the milestone can be successful by completing the original targeting abstraction even when full-action admission gains are smaller or zero. No implementation is included in this review.','']
    (R/'reports/battle-capability-priorities.md').write_text('\n'.join(lines),encoding='utf-8',newline='\n')
    print('Ranked seven capabilities; recommend targeting:',len(targets),'script frontiers;',len(linked),'linked magic;',len(learned),'blocked learned')

if __name__=='__main__':main()
