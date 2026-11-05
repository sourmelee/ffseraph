"""Source-delegated ConfigFunc and MenuSelectFunc scalar conformance.

Consume Oracle's existing menu/save contracts and named original functions.
Widget/input/audio/save-eligibility callbacks are explicit prescribed services;
no retail tables or strings are exported, and Oracle is never modified.
"""
import itertools
import random
import sys
sys.dont_write_bytecode=True
from battle_capability_census import R,git,sha,write
ORACLE='10d02645de06db1880a7a95488c8aeeff42ece88'
BINARY='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
OFFSETS=[0x1a138,0x1a13c,0x1a140,0x1a144,0x1a148,0x1a14c,0x1a150,0x1a154,0x1a158,0x1a15c]

def main():
    helper=R.parent/'Python/tools/arm_harness.py'
    assert helper.read_bytes().replace(b'\r\n',b'\n')==git(R.parent/'Python','show',ORACLE+':tools/arm_harness.py').replace(b'\r\n',b'\n')
    sys.path[:0]=[str(R/'build/arm-oracle-deps'),str(helper.parent)]
    from arm_harness import ArmHarness
    binary=R.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so';assert sha(binary.read_bytes())==BINARY
    h=ArmHarness(str(binary),native=('ConfigFunc','MenuSelectFunc'),null_guard=True)
    find=lambda token:next(n for n in h.fstarts.values() if token in n)
    game,menu,widget=[h.alloc(n) for n in [0x50000,0xc70,0x100]];h.set_applet(game)
    items={i:h.alloc(0xc0) for i in range(0x18d,0x1d4)}
    h.retval[find('MenuWidget7GetItemEi')]=lambda a:items.get(a[1],0)
    h.retval[find('IsPaymentItemEnable')]=1
    h.retval[find('IsNoPaymentUseChipTuneBGM')]=0
    h.retval[find('IsReserveTrack')]=0
    trigger=repeat=0;save=0;sound=[]
    h.retval[find('KeyTriggerEi')]=lambda a:bool(trigger&a[1])
    h.retval[find('KeyRepeatEi')]=lambda a:bool(repeat&a[1])
    h.retval[find('IsSaveEnabledEv')]=lambda a:save
    h.retval[find('ReserveSEEi')]=lambda a:sound.append(a[1]) or 0
    prescribed=['ReserveSoftEii','MenuWidget7GetItemEi','MenuWidget6UpdateEv','SetBGMVolumeEi','SetSEVolumeEi','IsPaymentItemEnable','IsNoPaymentUseChipTuneBGM','IsReserveTrack','ReserveBGMEib','SetFixScreen','KeyTriggerEi','KeyRepeatEi','ResetWidgetEbb','ReserveSEEi','IsSaveEnabledEv']
    allowed={find(token) for token in prescribed}
    rows=['SERAPH_MENU_SYSTEM_ARM_V1'];rng=random.Random(20261105);counts={'C':0,'M':0}
    def row(kind,values):rows.append(kind+' '+' '.join(map(str,values)));counts[kind]+=1
    def verify():
        assert not h.null_hits,h.null_hits
        assert all(name in allowed for name,args in h.calls),h.calls
    ids=[*range(0x1b4,0x1c9),*range(0x1cd,0x1d1),-1,0,0x1c9,0x1d3]
    for ident,case in itertools.product(ids,range(16)):
        h.write(game,bytes(0x50000));h.write(menu,bytes(0xc70));h.write(widget,bytes(0x100));h.w64(menu+0xc20,widget)
        before=[rng.randrange(101),rng.randrange(101),rng.randrange(3),rng.randrange(2),rng.randrange(2),rng.randrange(2),rng.randrange(6),rng.randrange(6),rng.randrange(2),rng.randrange(2)]
        bgm=[-1,0,1,10,50,99,100,101][case%8];se=[101,100,99,50,10,1,0,-1][case%8]
        for off,value in zip(OFFSETS,before):h.w32(game+off,value)
        h.w32(game+0x104,7);h.w32(widget+0x40,1);h.w32(widget+0x44,ident)
        h.w32(items[0x1d1]+0xa8,bgm);h.w32(items[0x1d2]+0xa8,se)
        for p in items.values():h.w8(p+0x12,0);h.w32(p+0x74,0)
        h.call(find('ConfigFuncEv'),menu);verify()
        row('C',[ident,bgm,se,*before,*[h.r32(game+off,True) for off in OFFSETS]])
    for selected,key,mask,save in itertools.product([7,8,9],[0,0x100000,0x400000,0x500000],[0xffffffff,0],range(2)):
        h.write(menu,bytes(0xc70));h.w32(menu+0x1c,mask);h.w32(menu+0x20,selected);h.w32(menu+0x38,2);trigger=key;repeat=0;sound=[]
        result=h.call(find('MenuSelectFuncEv'),menu);verify()
        row('M',[selected,key,mask,save,result,*[h.r32(menu+off,True) for off in [0x14,0x20,0x38,0x40]],len(sound),*sound])
    target=R/'tests/fixtures/menu_system_arm_156.txt';target.write_text('\n'.join(rows)+'\n',encoding='utf-8',newline='\n')
    paths=['tools/arm_harness.py','docs/development/menus_ui_survey.md','docs/development/contract_ffseraph_saves.md','docs/development/contract_help.md','docs/formats/menu_text.md','docs/formats/saves.md','docs/formats/events.md','ffd/menus/screens_misc.py','ffd/menus/screens.py','ffd/field/scheduler.py','ffd/field/map_header.py']
    write(R/'reports/menu-system-authority-156.json',dict(oracle_head=ORACLE,adoption='Config property groups, save/suspend control flow and existing VM save gate; desktop checkpoint storage stays separate',
        authority=[dict(path=p,commit=ORACLE,sha256=sha(git(R.parent/'Python','show',ORACLE+':'+p))) for p in paths],
        original_binary_sha256=BINARY,decoded_source_sha256=sha((R.parent/'Decomp/Functions/libjniproxy_c.c').read_bytes()),
        cases=counts,top_level_original_calls=sum(counts.values()),fixture_sha256=sha(target.read_bytes()),
        named_functions=['MenuClass::ConfigFunc','MenuClass::MenuSelectFunc','MenuClass::SuspendFunc','FieldClass::IsSaveEnabled'],
        executed_functions=['MenuClass::ConfigFunc','MenuClass::MenuSelectFunc'],prescribed_services=prescribed,null_hits=0,
        storage_contract='Existing deterministic .ffs checkpoints; no save.bin import/export or automatic suspend adoption',
        presentation='Keyboard adapter and existing PC skin; original mobile-only touch/orientation rows are not exposed',genuine_re_blockers=[]))
    print(counts)

if __name__=='__main__':main()
