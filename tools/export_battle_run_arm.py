"""Export CheckEscape frame projections using FFOracle's original ARM harness."""
import argparse
import hashlib
from pathlib import Path
import random
import sys

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("oracle", type=Path)
parser.add_argument("library", type=Path)
args = parser.parse_args()
sys.path.insert(0, str(args.oracle.resolve() / "tools"))
import action_oracle as ao

oracle = ao.BO.BattleOracle(str(args.library))
oracle.native += ao.action_natives(oracle)
print("# ARM SHA256", hashlib.sha256(args.library.read_bytes()).hexdigest())
print("# name start_flags status state debt monitor wait_menu active_config seq bottom"
      " followed by four frames of result flags count phase message (inputs 1 1 1 0)")
cases = [
    ("clear", 0, 0, 0, 0, 0, 0, 0, -1, 0),
    ("forbidden", 16, 0, 0, 0, 0, 0, 0, -1, 0),
    ("ko", 0, 128, 0, 0, 0, 0, 0, -1, 0),
    ("off-field", 0, 0, 0x400, 0, 0, 0, 0, -1, 0),
    ("stopped", 0, 0, 2, 0, 0, 0, 0, -1, 0),
    ("debt", 0, 0, 0, 1, 0, 0, 0, -1, 0),
    ("monitor", 0, 0, 0, 0, 4, 0, 0, -1, 0),
    ("wait-menu", 0, 0, 0, 0, 0, 1, 0, -1, 0),
    ("active-menu", 0, 0, 0, 0, 0, 1, 1, -1, 0),
    ("busy", 0, 0, 0, 0, 0, 0, 0, 0, 0),
    ("dialogue", 0, 0, 0, 0, 0, 0, 0, -1, 1),
]
for case in cases:
    _, flags, status, state, debt, monitor, menu, active, seq, dialogue = case
    bt, actors, _ = ao.escape_scenario(random.Random(12), "escape")
    actor = actors[0]
    actor.b[0], actor.status, actor.state, actor.b[0x504] = 1, status, state, 0
    bt.party_count, bt.phase, bt.phase_step = 1, 2, 0
    bt.phase_timer, bt.phase_timer2 = 19, 20
    bt.control_flags = bt.msg_on = bt.msg_timer = bt.msg_icon = 0
    bt.escape_count, bt.escape_frames = 7, 2
    bt.start_flags, bt.enemy_turns, bt.flags_7df0 = flags, debt, monitor
    bt.wait_mode, bt.menu_depth, bt.cfg_active = menu, 2, active
    bt.menu_busy, bt.seq, bt.dmg_phase, bt.script_display = 0, seq, 0, 0
    bt.pending, bt.formation_script, bt.bottom_msg = [-1] * 13, 0, 0
    ao.install_action(oracle, bt, actors)
    ao.install_ui(oracle, 0)
    frames = []
    for index, held in enumerate((1, 1, 1, 0)):
        oracle.w8(ao.ESC_BTN + 0x12, held)
        oracle.w8(oracle.BC + 0x7d78, dialogue if index else 0)
        result = oracle.call(oracle.syms["_ZN11BattleClass11CheckEscapeEv"], oracle.BC)
        frames.extend((result & 1, oracle.r32(oracle.BC + 0x7dec) & 3,
                       oracle.r32(oracle.BC + 0x7e84), oracle.r32(oracle.BC + 0x6dfc),
                       oracle.r8(oracle.BC + 0x7c6c)))
    print(*case, *frames)
