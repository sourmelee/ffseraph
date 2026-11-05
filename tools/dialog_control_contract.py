"""Consume immutable dialog/message/text models; export synthetic scalar conformance.

No original calls, retail dialogue or raw event packets are exported. The finder
loads every ffd dependency from the same commit, excluding Oracle's working tree.
"""
import importlib.abc
import importlib.util
import sys
from collections import Counter
from pathlib import Path
sys.dont_write_bytecode = True
from battle_capability_census import R, git, load, sha, write
ORACLE = 'a966923aae670491b05fa6e6eec4a02ac998b168'

class Pinned(importlib.abc.MetaPathFinder, importlib.abc.Loader):
    def __init__(self):
        self.paths = set(git(R.parent/'Python','ls-tree','-r','--name-only',ORACLE,'ffd').decode().splitlines())
        self.modules = {}
        self.pins = {}
    def find_spec(self, fullname, path=None, target=None):
        if fullname != 'ffd' and not fullname.startswith('ffd.'):return None
        stem = fullname.replace('.', '/')
        package = stem+'/__init__.py' in self.paths
        filename = stem+'/__init__.py' if package else stem+'.py'
        if filename not in self.paths:raise ImportError('Unpinned dependency '+fullname)
        self.modules[fullname] = filename
        return importlib.util.spec_from_loader(fullname,self,is_package=package)
    def create_module(self, spec):return None
    def exec_module(self, module):
        filename=self.modules[module.__name__]
        raw=git(R.parent/'Python','show',ORACLE+':'+filename)
        self.pins[filename]=sha(raw)
        module.__file__='immutable/'+filename
        exec(compile(raw,module.__file__,'exec'),module.__dict__)

def main():
    pinned=Pinned();sys.meta_path.insert(0,pinned)
    from ffd.field import vm_vars as vm, dialog_ops as dialog, message
    from ffd.field.field_view import FieldWords
    from ffd.text.field_text import FieldText
    from ffd.text.layout import GameText
    raw=git(R.parent/'Python','show',ORACLE+':tests/fixtures/field_dialog_vectors.json')
    doc=__import__('json').loads(raw);pinned.pins['tests/fixtures/field_dialog_vectors.json']=sha(raw)
    rows=['SERAPH_DIALOG_CONTROL_MODEL_V1'];counts=Counter()
    def row(kind,values):rows.append(kind+' '+' '.join(map(str,values)));counts[kind]+=1
    for v in doc['vectors']:
        s=v['state'];op=bytes.fromhex(s['op'])
        if op[0] not in (0x30,0x31):continue
        m=vm.FieldMem()
        for off,val in s['fc'].items():m.w32(int(off,0),val)
        before=[m.fc[0x5b0],m.fc[0x5b1]]
        frame=[0x5a5a5a5a]*17;frame[3]=s['frame3'];d=dialog.Dialog(s['sentence'],bool(s['active']))
        dialog.run_dialog_op(m,op,frame,d)
        assert frame==v['expect']['frame'] and [list(h) for h in d.hooks]==v['expect']['hooks']
        assert {off:m.r32(int(off,0)) for off in v['expect']['fc']}==v['expect']['fc']
        row('O',[op[0],op[1] if len(op)>1 else 0,*before,m.fc[0x5b0],m.fc[0x5b1],int(op[0]==0x31)])
    offsets=[message.MODE,message.NEXT,message.STYLE,message.FLAGS,message.PAGE,message.LINES,message.CHARS,message.TIMER,message.AUTO,message.COUNT]
    c=bytearray(256);c[0x6c]=2;c[0x6d]=12;c[0x6e]=0;c[0x70]=3
    for mode in range(6):
      for style in [0,2]:
       for page in [-1,0,2147483647]:
        for size in [0,31,32]:
            initial=[mode,mode,style,15,page,2,7,9,4,8]
            m=vm.FieldMem()
            for off,val in zip(offsets,initial):m.w32(off,val)
            m.w32(message.NEXT,0);queue=[(6,7)]*size
            def add(t,p):
                if len(queue)<32:queue.append((t,p))
            message.move_message(m,c,[b'line']*8,message.Input(),add,dict(keys=0,touch14=0))
            out=[message._s32(m.r32(off)) for off in offsets]
            row('L',[*initial,size,*out,len(queue)])
    class Graphics:
        font=None
        def _call(self,*args):pass
    # Record the named text hooks, preserving the contract's pre-font coordinates.
    for skip in [0,1]:
     for pos in [-1,0,1,2]:
      for mode in [0,1,3]:
       for money in [-2147483648,-1,0,2147483647]:
        fw=FieldWords();fw.fc[0x5b0]=skip;fw.set_i(0x368,pos);fw.set_i(0x340,mode)
        g=Graphics();gt=GameText(g,sysmes={0xcb:b'TOK'},money=money)
        windows=[];strings=[];names=[]
        gt.draw_window=lambda g,*a:windows.append(a)
        gt.draw_string=lambda *a:strings.append(a)
        ft=FieldText(fw,gt,name=b'synthetic');ft.draw_message_name=lambda *a:names.append(a)
        ft.draw_message_text=lambda *a:None
        ft.draw_message(g);ft.draw_money_window(g)
        window=windows[0] if windows else (0,0,0,0,0)
        string=strings[0] if strings else (b'',0,0,0)
        row('P',[skip,pos,mode,money,int(bool(names)),ft.message_window_start_y(),int(bool(windows)),*window,*string[1:],string[0].hex() or '-'])
    output=R/'tests/fixtures/dialog_control_model.txt';output.write_text('\n'.join(rows)+'\n',encoding='utf-8',newline='\n')
    write(R/'reports/dialog-control-authority-153.json',dict(oracle_commit=ORACLE,
        sources=[dict(path=p,sha256=h) for p,h in sorted(pinned.pins.items())],
        original_binary_sha256=doc['so_sha256'],portable_schema=doc['schema'],
        checks=dict(counts),fixture_sha256=sha(output.read_bytes()),new_original_calls=0,
        scope='20 original opcode vectors; synthetic reset lifecycle and text gate/geometry model projections',
        presentation_limit='Named draw hooks before font rasterization; existing PC skin retained explicitly',
        classification='IMPLEMENTATION GAP',genuine_re_blockers=[]))
    print(dict(counts))

if __name__=='__main__':main()
