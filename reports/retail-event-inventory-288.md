# Retail event inventory and Mt. Gulg

The scan uses FFSeraph baseline `f15aa2cea0abcf5eec350fe549089d0d068f1c56`
and FFOracle `b913dbefd22cb44987d5195b772adb431a9007ab`. It reads the portable
Android 1.2.0 profile and the six scratchpad archives recorded by the
launcher. The Android index yields 1,679 map contexts with 18,833 event
records and 166,863 command blocks. There are 15,466 distinct event hashes.
The Android battle corpus contains 1,887 formations, 2,050 script slots,
840 distinct scripts and 23,768 reachable instructions. The boot tables
include 512 magic and 50 command records.

| Installed Mobile archive | Map records | Field events | Battle scripts | Defined formation slots |
| --- | ---: | ---: | ---: | ---: |
| Chapter1 | 164 | 1,652 | 176 | 201 |
| Chapter3 | 127 | 1,208 | 202 | 148 |
| Chapter4 | 116 | 1,109 | 222 | 133 |
| Chapter5 | 105 | 1,111 | 218 | 130 |
| ChapterGladiatorHall | 10 | 78 | 214 | 19 |
| ChapterOnline | 164 | 1,652 | 176 | 201 |

There were no map or script decoding errors with these inputs. Chapter1 and
ChapterOnline share all 164 map hashes. The launcher uses the scratchpads as
artwork sources. Their original Mobile event opcodes and battle scripts are
indexed with the Mobile decoders and have no FFSeraph runtime verdicts.

The tool writes hashes, IDs, command locations, direct field control links,
battle entry points, aliases and formation use. Android dispatch candidates
are a source-code comparison. They can include unreachable branches under
real game conditions, and they exclude unsupported operands in implemented
dispatchers. Imported headless traces match exact bank, map, event, block
and source offset. A visit only establishes command coverage. Campaign
completion requires a separate endpoint assertion.

## Headless runs

The copied ordinary 0.1.286 recovery starts in story bank 5 at Map 808,
tile (7,9), frame 1109275. Existing reports cover the preceding cutscene
and the route through Map 806. The new path uses directions `00003330`
(0 up, 3 right) at normal field input. Map 808 event 16 leads to Map 814,
then Map 813 event 9 starts Formation 200. The south branch reached
Map 808 event 14 and confirmed the scripted turn-back. Test inputs and
checkpoints remain local under `build/event-audit-287`.

1. **Spell 441, Fire Slash.** The preserved prefix is frame 1114446,
   runtime fingerprint `14370067208832140882`. A neutral tick reproduces the
   original family guard. The shared owner runs the physical and Fire
   packets, applies the damage, renders the effect and retires the script.
   The first action ends at frame 1114535 with fingerprint
   `6752095208436407119`. Party slot 0 changes from 4454 to 3877 HP, the
   caster retains 6250 MP, and the action consumes four RNG draws.
2. **Five-target nested effects.** The second prefix is frame 1115315,
   fingerprint `3823157437628331423`. Bank-0 PC 28795 creates effect 4/179,
   one root and 16 child controllers per target. The retry owns and renders
   85 controllers and passes the scripted return from Formation 200 at
   frame 1115508. It starts Formation 201 on the same map.
3. **Spell 442.** The third prefix is frame 1116798, fingerprint
   `17872430907232099963`. The action uses existing target lists, effect,
   attack modifiers and formula damage services. It retires at frame
   1116981 with runtime fingerprint `13562179967667198382`. Formation 201
   returns to the field script at frame 1117134 with persistent fingerprint
   `3488381213331468326`. The script advances through the reward dialogue.
   Its next stop is the message-append guard on Map 813 at frame 1120010,
   with exact prefix fingerprint `11179717003757716157`.

The original Android ELF is SHA-256
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
The retail `bsc.dat` is
`2c6265f4b71421f0d5ee0a8df45253ea88e4991a76ec73e02c9af8c545c2e8b1`.
FFOracle and original ARM agree on 72 comparisons of the three exact
ATTACK packets. The original effect allocator and FFOracle both accept
15 instances of 4/179 with all children, one instance with its parent only,
and return null on the next request. Finalizing the roots returns all 256
controllers. The native regression checks the same capacity and releases
the effect texture references.

Six focused CTests passed. The Fire Slash replay and render check passed
on the active Android import and converted Mobile artwork data. The two
formation returns and the post-battle dialogue were driven headlessly on
Android 1.2.0. There were no jobs or learned-ability admissions in this batch.

## Priority queue

Unverified mandatory branches take priority over opcode frequency. The
Android scan finds 254 packets across ten field dispatch candidates
and 46 instructions across six battle dispatch candidates. The counts
exclude separate operand-dependent gaps.

1. Replay the exact message-append stop on Map 813 and finish the post-battle
   scene. Watch for field battle scheduling on the continuation. Opcode
   0x54 occurs on nearby story-bank-5 Maps 816, 817 and 818.
2. Prioritize shared battle command or audio services when an ordinary
   encounter reaches them. CLEAR_COMMAND has 27 static sites in six
   distinct battle scripts, and BGM / BGM_0 have 14 sites.
3. Queue remaining field control and menu branches once the mandatory path
   is clear. RandomJump has 119 sites. OpenPartyMenu and OpenSpecialMenu have
   34 and 30 sites, including shared common events.

Use a new output path each time. Include local logs with `--field-trace`
when a headless run records command locations.

```powershell
python -B tools/retail_event_inventory.py build/portable-launcher/launcher-data build/retail-events.json
```
