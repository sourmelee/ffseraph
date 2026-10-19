"""Original Help dialog, keyboard navigation and MenuFunc timing; fixed 0.13.0 harness."""
from pathlib import Path
import hashlib,json,random,sys
ROOT=Path(__file__).resolve().parents[1]
helper=ROOT/'build/disabled-layer-arm-source/arm_harness.py'
assert hashlib.sha256(helper.read_bytes()).hexdigest()=='8e189f3b7044463fbda3eafd39a990ef972f8bc94562fd54d1d41e68a9df6104'
sys.path[:0]=[str(ROOT/'build/arm-oracle-deps'),str(helper.parent)]
from arm_harness import ArmHarness
binary=ROOT.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
assert hashlib.sha256(binary.read_bytes()).hexdigest()=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
native=('13SetHelpDialogEiib','8HelpFuncEv','12HelpFuncPageEv','14HelpFuncColumnEv',
        '8MenuFuncEv','10KeyTriggerEi','9KeyRepeatEi','11ReserveSoftEii',
        '18GetHelpColumnCountEv','16GetHelpPageCountEi','14SoundCtrlClass9ReserveSE','MATH_')
h=ArmHarness(str(binary),native=native,null_guard=True)
game,menu,counts=[h.alloc(n) for n in (0x80000,0x2000,64)];h.set_applet(game)
sizes=[31,13,27,8,5,10,3,15,48,7,21,8,6,29,2]
h.w32(game+0x7bfd0,15);h.w64(game+0x7bfd8,counts)
for i,n in enumerate(sizes):h.w32(counts+4*i,n+1)
find=lambda token:next(n for n in h.fstarts.values() if token in n)
offsets=[0x888,0x88c,0x890,0x894,0x898,0x89c,0x8a0,4,8,0x18]
keys=[0,0x100000,0x400000,0x20000,0x80000,0x10000,0x40000,0x20,0x10,0x40,0x4,0x100]
r=random.Random(20261020);rows=[];seams=set()
for case in range(512):
    kind=0 if case<64 else 1 if case<320 else 2
    col=r.randrange(14);pg=r.randrange((sizes[col]+16)//17);state=r.choice([1,2]);nxt=r.choice([1,2])
    initial=[state,nxt,col,pg,-1,r.randrange(2),r.randrange(10),r.randrange(3),r.choice([0,4,5,6,0x7fffffff]),r.choice([0,13,0x7fffffff])]
    trigger=r.choice(keys);repeat=r.choice(keys);widget=r.choice([0,0x186,20000+col]);hover=r.choice([0,20000+r.randrange(14)])
    args=[r.randrange(14),0,r.randrange(2)];args[1]=r.randrange((sizes[args[0]]+16)//17)
    h.write(menu,bytes(0x2000));h.write(game+0xb0,bytes(64));h.w32(game+0xb0+0x14,99)
    h.w32(game+0xa4,99);h.w32(game+0xa8,99);h.w32(game+0x17548,trigger);h.w32(game+0x1754c,repeat)
    for off,v in zip(offsets,initial):h.w32(menu+off,v&0xffffffff)
    h.w32(menu+0x10,11);h.w32(menu+0x14,11);h.w32(menu+0xba8,widget);h.w32(menu+0xbac,hover)
    symbol=find('13SetHelpDialogEiib' if kind==0 else '8HelpFuncEv' if kind==1 else '8MenuFuncEv')
    h.null_hits.clear();ret=h.call(symbol,menu,*args) if kind==0 else h.call(symbol,menu)
    assert not h.null_hits,(case,h.null_hits)
    resets=0
    for name,a in h.calls:
        assert 'ResetWidget' in name or '_sprintf' in name or 'MoveWidget' in name,(case,name,a)
        if 'ResetWidget' in name:
            assert a[1:3]==[1,1];resets+=1
        seams.add(name)
    signed=lambda v:v if v<0x80000000 else v-0x100000000
    expected=[signed(h.r32(menu+off)) for off in offsets]
    expected += [h.r32(game+0xa4),h.r32(game+0xa8),h.r32(game+0xb0+0x14),h.r8(game+0xb0+1),h.r8(game+0xb0+0x1d),h.r32(game+0xb0+8),resets,0 if kind==0 else ret&1]
    rows.append([kind,*initial,trigger,repeat,widget,hover,*args,*expected])
payload=('SERAPH_FIELD_HELP_ARM_V1\n'+'\n'.join(' '.join(map(str,row)) for row in rows)+'\n').encode()
(ROOT/'tests/fixtures/field_help_arm.txt').write_bytes(payload)
report=dict(helper_commit='35d1207868f7ef3b072d0d529b5b08a56b4bdb96',helper_snapshot=str(helper.relative_to(ROOT)).replace('\\','/'),helper_sha256=hashlib.sha256(helper.read_bytes()).hexdigest(),
    binary='../Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so',binary_sha256=hashlib.sha256(binary.read_bytes()).hexdigest(),
    decompile='../Decomp/Functions/libjniproxy_c.c',decompile_sha256=hashlib.sha256((ROOT.parent/'Decomp/Functions/libjniproxy_c.c').read_bytes()).hexdigest(),
    fixture='tests/fixtures/field_help_arm.txt',fixture_sha256=hashlib.sha256(payload).hexdigest(),exporter_sha256=hashlib.sha256(Path(__file__).read_bytes()).hexdigest(),
    seed=20261020,cases=len(rows),set_dialog=64,help_func=256,menu_func=192,native=list(native),prescribed_services=sorted(seams),null_hits=0,
    scope='Exact help scalar state, MenuFunc stage/timers, return, sound and soft reservations, widget-reset count. ResetWidget is a recorded PC widget seam; MoveWidget is inert untouched input; printf is diagnostic. No Android widgets, rendering, privacy link, config-parent return, allocation or full-menu ARM parity claimed.')
(ROOT/'reports/field-help-arm.json').write_text(json.dumps(report,indent=2)+'\n')
print('Exported',len(rows),'original Help/MenuFunc records; zero NULL accesses.')
