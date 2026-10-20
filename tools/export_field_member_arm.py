"""Read-only character/item references from original ARM; frozen 0.13.0 harness."""
from pathlib import Path
import hashlib,json,sys
ROOT=Path(__file__).resolve().parents[1]
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
helper=ROOT/'build/disabled-layer-arm-source/arm_harness.py'
assert sha(helper)=='8e189f3b7044463fbda3eafd39a990ef972f8bc94562fd54d1d41e68a9df6104'
sys.path[:0]=[str(ROOT/'build/arm-oracle-deps'),str(helper.parent)]
from arm_harness import ArmHarness
binary=ROOT.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
assert sha(binary)=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
native=('17GetReferenceCharaEiii','16GetReferenceItemEiii','14IsAbilityLearnEii','11GetMemberNoEi','11GetItemDataEi')
h=ArmHarness(str(binary),native=native,null_guard=True)
game,field=[h.alloc(n) for n in (0x80000,0x10000)];h.set_applet(game)
find=lambda token:next(n for n in h.fstarts.values() if token in n)
rows=[];seams=set()
for case in range(768):
    kind=case//512;typ=(case//32)%8 if kind==0 else [0,1,2,4,5,6,7,8][(case-512)//32]
    j=case%32;member=case%24;item=case%640
    indexes={0:[0,1,-1,2],1:[0,1,2,-1,3],2:list(range(18)),3:[-386,-1,0,1,127,223],4:[-1,0,1,2,3,4,5],5:[0,1,7,8,63,127,128,2147483647],6:[-1,0,1,2],7:[-1,0,1,2,3,4,5]}
    i=indexes[typ][j%len(indexes[typ])] if kind==0 else j%12-1
    arg=member if kind==0 else item
    if kind==0 and typ!=5 and j in (30,31):arg=-1 if j==30 else 24
    pattern=lambda size:bytes((case*17+o*13+(o>>3))&255 for o in range(size))
    image=bytearray(pattern(0x4c4 if kind==0 else 0x60))
    if kind==0:image[0x34]=case%24
    base=game+0x1a180+member*0x4c4 if kind==0 else game+0x25380+item*0x60
    h.write(base,bytes(image))
    party=[member if j%3==0 and n in (2,6) else (member+1+n)%24 for n in range(8)]
    h.w32(game+0x21424,0)
    for n,v in enumerate(party):h.w32(game+0x21428+4*n,v)
    shared=pattern(16);h.write(game+0x214f4,shared);h.w32(game+0x21730,0)
    before=h.read(base,len(image));h.null_hits.clear()
    ret=h.call(find('17GetReferenceCharaEiii' if kind==0 else '16GetReferenceItemEiii'),field,arg,typ,i)&0xffffffff
    assert not h.null_hits,(case,h.null_hits)
    for name,a in h.calls:assert '_sprintf' in name,(case,name,a);seams.add(name)
    assert h.read(base,len(image))==before,case
    rows.append([case,kind,arg,typ,i,ret,len(h.calls)])
payload=('SERAPH_FIELD_MEMBER_ARM_V1\n'+'\n'.join(' '.join(map(str,row)) for row in rows)+'\n').encode()
fixture=ROOT/'tests/fixtures/field_member_arm.txt';fixture.write_bytes(payload)
report=dict(helper_commit='35d1207868f7ef3b072d0d529b5b08a56b4bdb96',helper_snapshot=str(helper.relative_to(ROOT)).replace('\\','/'),helper_sha256=sha(helper),
    binary='../Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so',binary_sha256=sha(binary),decompile='../Decomp/Functions/libjniproxy_c.c',
    decompile_sha256=sha(ROOT.parent/'Decomp/Functions/libjniproxy_c.c'),fixture=str(fixture.relative_to(ROOT)).replace('\\','/'),fixture_sha256=sha(fixture),
    exporter_sha256=sha(Path(__file__)),cases=len(rows),member_records=512,item_records=256,native=list(native),prescribed_services=sorted(seams),null_hits=0,
    scope='Read-only return and diagnostic count against byte-patterned owned images; native ability/party/item callees. Negative ability and out-of-image magic aliases excluded; item stock retains its existing separate contract. No whole-family promotion.')
(ROOT/'reports/field-member-arm.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf8')
print('Exported',len(rows),'original reference records, zero NULL accesses.')
