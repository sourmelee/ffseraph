"""Original BGMFadeFunc clock/volume/stop evidence through the frozen ARM harness."""
from pathlib import Path
import hashlib,json,random,sys
ROOT=Path(__file__).resolve().parents[1]
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
helper=ROOT/'build/disabled-layer-arm-source/arm_harness.py'
assert sha(helper)=='8e189f3b7044463fbda3eafd39a990ef972f8bc94562fd54d1d41e68a9df6104'
sys.path[:0]=[str(ROOT/'build/arm-oracle-deps'),str(helper.parent)]
from arm_harness import ArmHarness
from unicorn.arm64_const import UC_ARM64_REG_S0
binary=ROOT.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
assert sha(binary)=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
h=ArmHarness(str(binary),null_guard=True)
find=lambda token:next(n for n in h.fstarts.values() if token in n)
sound,manager,source=[h.alloc(n) for n in (0x100,0x100,0x100)];h.w64(manager+8,source)
manager_name=find('GetSoundManagerv');volume_name=find('MtxSoundSource9SetVolumeEf')
h.retval[manager_name]=manager;volumes=[]
def capture(args):
    assert args[0]==source
    volumes.append(h.uc.reg_read(UC_ARM64_REG_S0));return 0
h.retval[volume_name]=capture
r=random.Random(20261020);rows=[]
for case in range(512):
    mode=r.choice([-1,0,1,2,255]);elapsed=r.choice([-2147483648,-2,-1,0,1,14,23,24,2147483647]);duration=r.choice([-2147483648,-1,0,1,15,24,2147483647]);volume=r.choice([0,1,50,100,137])
    h.write(sound,bytes(0x100));h.w32(sound+4,7);h.w32(sound+0x10,31)
    for offset,value in [(0x68,mode),(0x6c,elapsed),(0x70,duration),(0x44,volume)]:h.w32(sound+offset,value&0xffffffff)
    volumes.clear();h.null_hits.clear();ret=h.call(find('11BGMFadeFuncEv'),sound)&0xffffffff
    assert not h.null_hits,(case,h.null_hits)
    assert [n for n,a in h.calls] in ([],[manager_name,volume_name]),h.calls
    rows.append([mode,elapsed,duration,volume,h.r32(sound+0x68),h.r32(sound+0x6c),ret,volumes[0] if volumes else -1,h.r8(sound),h.r32(sound+4),h.r32(sound+0x10)])
payload=('SERAPH_AUDIO_FADE_ARM_V1\n'+'\n'.join(' '.join(map(str,row)) for row in rows)+'\n').encode()
fixture=ROOT/'tests/fixtures/audio_fade_arm.txt';fixture.write_bytes(payload)
report=dict(helper_commit='35d1207868f7ef3b072d0d529b5b08a56b4bdb96',helper_sha256=sha(helper),binary_sha256=sha(binary),
    decompile_sha256=sha(ROOT.parent/'Decomp/Functions/libjniproxy_c.c'),fixture='tests/fixtures/audio_fade_arm.txt',fixture_sha256=sha(fixture),exporter_sha256=sha(Path(__file__)),
    cases=len(rows),prescribed_services=[manager_name,volume_name],null_hits=0,scope='Complete fade mode/clock/return, exact float volume bits and deferred stop flag/kind/ID; platform manager/source are prescribed owners. No whole Android sound/mixer parity claimed.')
(ROOT/'reports/audio-fade-arm.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf8')
print('Exported',len(rows),'original sound-fade records; zero NULL accesses.')
