"""Consume existing immutable Oracle result/scene/text vectors; no new binary captures."""
import json,struct,sys
sys.dont_write_bytecode=True
from battle_capability_census import R,git,sha,write
from import_oracle_vectors import encode
ORACLE='10d02645de06db1880a7a95488c8aeeff42ece88'

def main():
    root=R.parent/'Python'
    paths=['ffd/battle/victory.py','ffd/battle/actor.py','ffd/battle/vectors.py','ffd/battle/escape.py',
        'ffd/battle/text.py','ffd/battle/text_vectors.py','ffd/shops/model.py',
        'tests/fixtures/battle_oracle_vectors.json','tests/fixtures/battle_text_vectors.json',
        'docs/formats/battle_resolution.md','docs/formats/battle_text.md']
    evidence=[]
    for p in paths:
        raw=git(root,'show',ORACLE+':'+p)
        assert (root/p).read_bytes().replace(b'\r\n',b'\n')==raw.replace(b'\r\n',b'\n'),p
        evidence.append(dict(path=p,git_sha256=sha(raw)))
    sys.path.insert(0,str(root))
    from ffd.battle import vectors as V,actor as A,text as T,text_vectors as TV
    from ffd.menus import text_vectors as MV
    def image(bt):
        raw=bytearray([0x5a])*0x8bc8
        for key,(off,size) in {**A.BCX,**A.SCENE}.items():raw[off:off+size]=(getattr(bt,key)&((1<<(8*size))-1)).to_bytes(size,'little')
        for key,(off,size) in V.BCX2.items():raw[off:off+size]=(getattr(bt,key,0)&((1<<(8*size))-1)).to_bytes(size,'little')
        for k,(ident,n) in enumerate(zip(bt.drop_items,bt.drop_nums)):
            struct.pack_into('<I',raw,0x7e30+4*k,ident&0xffffffff);struct.pack_into('<I',raw,0x7e58+4*k,n&0xffffffff)
        return raw
    cases=[];allcases=json.loads((root/paths[7]).read_bytes())['cases']
    for index,c in enumerate(allcases):
        if c['case'] not in ('result','scene'):continue
        bt,_=V.decode_state(c['state'])
        if c['case']=='scene' and bt.main_state!=3:continue
        ok,problems=V.replay(c);assert ok,problems
        before=image(bt);after=bytearray(before)
        for key,value in c['expect']['scene'].items():
            off,size=A.SCENE[key];after[off:off+size]=(value&((1<<(8*size))-1)).to_bytes(size,'little')
        assert not c['expect']['bcw']
        for key,value in c['expect']['bcx'].items():
            off,size=A.BCX[key];after[off:off+size]=(value&((1<<(8*size))-1)).to_bytes(size,'little')
        cases.append(dict(source_index=index,scene=c['case']=='scene',touch=c['args'].get('touch',0),
            before=before.hex(),after=after.hex(),grants=[x[1:] for x in c['expect']['hook_args'] if x[0]=='GameClass::AddItem'],
            sounds=c['expect']['hooks'].count('SoundCtrlClass::ReserveSE')))
    drawings=[]
    for index,c in enumerate(json.loads((root/paths[8]).read_bytes())['vectors']):
        if not any(op[0]=='result' for op in c['args']['ops']):continue
        ok,_=TV.replay(c);assert ok,index
        env=MV.Env(c['state']);bt=T.BattleText(env.game,env.g,lambda:0,lambda:0,{})
        mem=env.mem;items=[];drops=[]
        for k in range(10):
            ident=mem.s32(T.BC+T.B_RESULT_ITEMS+4*k);n=mem.s32(T.BC+T.B_RESULT_COUNTS+4*k);drops.append([ident,n])
            if 0<ident<640 and n>0:
                p=bt.item_data(ident);items.append([ident,mem.cstr(mem.u64(p)).hex(),mem.u8(p+0x10)])
        out=[]
        bt.window=lambda *a:out.append(['window',*a])
        bt.draw_icon=lambda *a:out.append(['icon',int(a[0]),int(a[1]),int(a[2])])
        bt.gc_fill_rect=lambda *a:out.append(['fade',*a])
        bt.text.set_color=lambda *a:None
        bt.text.get_system_message=lambda i:b'Title'
        bt.text.draw_string=lambda s,x,y,f:out.append(['text',s.hex(),x,y,f])
        bt.text.draw_value_string=lambda n,x,y,f:out.append(['count',n,x,y,f])
        bt.battle_result_draw()
        drawings.append(dict(source_index=index,drops=drops,items=items,fade=mem.s32(T.BC+T.B_FADE),draw=out))
    fixture=R/'tests/fixtures/item_result_oracle_157.fov'
    fixture.write_bytes(b'FOV1'+encode(dict(schema='seraph.item-result/1',cases=cases,drawings=drawings)))
    write(R/'reports/item-result-authority-157.json',dict(oracle_commit=ORACLE,
        binary_sha256='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e',
        evidence=evidence,fixture_sha256=sha(fixture.read_bytes()),result_cases=sum(not c['scene'] for c in cases),
        scene3_cases=sum(c['scene'] for c in cases),result_draw_vectors=len(drawings),
        existing_original_vectors_consumed=True,new_original_executions=0,
        presentation_dispatch_source=dict(path='../Decomp/Functions/libjniproxy_c.c',
            sha256=sha((R.parent/'Decomp/Functions/libjniproxy_c.c').read_bytes()),
            function='BattleClass::BattleSceneDraw(MtxGraphics3D*)',
            observation='Scene3 draws BattleDraw first, then BattleResultDraw; supplements the result-text contract at the frontend boundary'),
        prescribed_services=['Result vectors record AddItem arguments; bag behavior is checked separately against the existing AddItem owner',
            'Scene3 manager movement/effect queries return false, matching the existing vectors; SE1 is recorded',
            'ReserveSoft is consumed by the existing scene caller; font raster/window skin remain existing PC seams'],
        scope='Existing ARM expectations projected to scene scalars/ordered AddItem/SE; complete normalized BC image unchanged outside them. ResultDraw logical windows/rows/icons/counts/fade consume the verified text model; font raster remains a PC seam.',
        global_pins_moved=False,genuine_re_blockers=[]))
    print('Consumed',len(cases),'result/scene vectors and',len(drawings),'verified result-draw vectors')
if __name__=='__main__':main()
