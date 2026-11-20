from pathlib import Path
import hashlib,sys,itertools
root=Path(__file__).resolve().parents[1]
harness=root/'build/disabled-layer-arm-source/arm_harness.py'
assert hashlib.sha256(harness.read_bytes()).hexdigest()=='8e189f3b7044463fbda3eafd39a990ef972f8bc94562fd54d1d41e68a9df6104'
sys.path[:0]=[str(root/'build/disabled-layer-arm-source'),str(root/'build/arm-oracle-deps')]
from arm_harness import ArmHarness
binary=root.parent/'Android/FF DIMENSIONS/lib/arm64-v8a/libjniproxy.so'
assert hashlib.sha256(binary.read_bytes()).hexdigest()=='4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e'
h=ArmHarness(str(binary),native=(),null_guard=True)
find=lambda token:next(n for n in h.fstarts.values() if token in n)
game,battle,script=[h.alloc(n)for n in (0x50000,0x8bc8,32)]
h.set_applet(game)
for name in h.fstarts.values():
 if 'BufferControl3Get' in name:h.retval[name]=script
order=[]
selected=0
reject=False
mutate=False
def start(args):
 global selected
 assert args[0]==battle and args[1]==0 and args[3:5]==[0,1002],args
 selected=(args[2]-battle-0x1a8)//0x840
 order.append(('start',selected))
 return 0 if reject else 1
def execute(args):
 order.append(('exec',selected))
 if mutate and selected==0:
  h.w8(battle+0x1a8+5*0x840,0)
  h.w8(battle+0x1a8+7*0x840,1)
 return 0
h.retval[find('StartBattleScript')]=start
h.retval[find('BattleScriptExec')]=execute
profiles=0
for mask,reject,mutate in itertools.product(range(8),(False,True),(False,True)):
 h.write(battle,bytes(0x8bc8));h.w32(battle+0x8bc0,1002)
 expected=[];present={slot for bit,slot in enumerate((0,5,12))if mask>>bit&1}
 for slot in present:h.w8(battle+0x1a8+slot*0x840,1)
 for slot in range(13):
  if slot not in present:continue
  expected.append(('start',slot))
  if not reject:
   expected.append(('exec',slot))
   if mutate and slot==0:present.discard(5);present.add(7)
 order.clear()
 h.call(find('BattleClass7InitBtlEv'),battle)
 assert order==expected,(mask,reject,mutate,order,expected)
 assert not h.null_hits
 profiles+=1
print(profiles,'original ARM InitBtl actor-order, start-rejection and first-frame interleaving profiles matched')
print('The check isolates callee bodies and verifies native InitBtl orchestration.')

