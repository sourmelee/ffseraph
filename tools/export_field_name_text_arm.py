"""Original message/member tag parser, with allocation/libc string seams."""
from pathlib import Path
import hashlib,json,sys
p=Path(__file__).resolve().parents[1]
sys.path[:0]=[str(p/'build/arm-oracle-deps'),str(p.parent/'Python/tools')]
from arm_harness import ArmHarness
library=p.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
digest=hashlib.sha256(library.read_bytes()).hexdigest();assert digest=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
native=('StrParseMessageOneLine','StrParseWords','StrGetTagEnd','StrParseRegular','StrRegularToType','StrGetRegularName','MATH_')
h=ArmHarness(str(library),native=native,null_guard=True)
def cstr(at):
    out=bytearray()
    while h.r8(at+len(out)):out.append(h.r8(at+len(out)))
    return bytes(out)
def dup(value):
    at=h.alloc(len(value)+1);h.write(at,value+b'\0');return at
def memcpy(a):h.write(a[0],h.read(a[1],a[2]));return a[0]
def strchr(a):
    value=cstr(a[0]);at=(value+b'\0').find(bytes([a[1]&255]));return a[0]+at if at>=0 else 0
def strstr(a):
    at=cstr(a[0]).find(cstr(a[1]));return a[0]+at if at>=0 else 0
def sprintf(a):
    assert cstr(a[1])==b'%s%s',cstr(a[1])
    return dup(cstr(a[2])+cstr(a[3]))
def atoi(a):
    s=cstr(a[0]).decode().lstrip();sign=1
    if s[:1] in ('+','-'):sign=-1 if s[0]=='-' else 1;s=s[1:]
    digits=''
    for ch in s:
        if not ch.isdigit():break
        digits+=ch
    return sign*int(digits or '0')
h.retval.update({'strlen':lambda a:len(cstr(a[0])),'memcpy':memcpy,'strchr':strchr,'strstr':strstr,
    '_Z7_MALLOCi':lambda a:h.alloc(a[0]),'_Z11_STRDUP_TMPPKc':lambda a:dup(cstr(a[0])),
    '_Z7_STRDUPPKc':lambda a:dup(cstr(a[0])),'_ZN9GameClass8_sprintfEPKcz':sprintf,'_Z4ATOIPKc':atoi,
    '_ZN3App17setMemoryListTypeEi':0,'_ZN3App19resetMemoryListTypeEv':0})
rows=[];seams=set()
for case in range(192):
    h.clear_heap();game=h.alloc(0x60000);h.set_applet(game)
    names=[('Sol','Aigis','Custom','Dusk','')[((i+case)//7)%5]+str((i+case)%21) for i in range(21)]
    if case%8==7:names=[str(i) for i in range(21)]
    for i,name in enumerate(names):h.write(game+0x1a180+i*0x4c4,name.encode()+b'\0')
    index=case%21;other=(case*7)%21
    samples=['', 'Plain line\nOther line',f'Hello, <cha{index}>!',f'<cha{index}><cha{other}>',
        f'Prefix <cha {index}suffix> end',f'<cha+{index}> / <cha>',f'Speaker <cha{index}>',f'<cha<cha{index}>ignored>']
    text=samples[case%8];before=h.read(game+0x1a180,21*0x4c4)
    h.null_hits.clear();out=h.call('_ZN9GameClass22StrParseMessageOneLineEPKc',game,dup(text.encode()))
    assert not h.null_hits,(case,h.null_hits,h.call_names())
    assert h.read(game+0x1a180,21*0x4c4)==before
    for name,args in h.calls:
        assert name in h.retval,(name,args)
        seams.add(name)
    rows.append([text,*names,cstr(out).decode()])
payload=('SERAPH_FIELD_NAME_TEXT_ARM_V1\n'+'\n'.join(' '.join(v.encode().hex() or '-' for v in row) for row in rows)+'\n').encode()
(p/'tests/fixtures/field_name_text_arm.txt').write_bytes(payload)
(p/'reports/field-name-text-arm.json').write_text(json.dumps(dict(binary_sha256=digest,fixture_sha256=hashlib.sha256(payload).hexdigest(),cases=192,native=list(native),prescribed_services=sorted(seams),scope='Whole StrParseMessageOneLine member-name outputs including nested prefix/first-result rule. Actual StrGetRegularName reads 21 owned member statuses without mutations; clean NULL guard. libc/string formatting, temporary allocation and memory-list markers prescribed. No other regular-name providers or font layout claimed.'),indent=2)+'\n')
print('Exported192 original member-name text records')
