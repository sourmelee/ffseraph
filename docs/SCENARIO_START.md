# Scenario start and party seeding (0.1.17)

Current0.1.19: scenario metadata byte7 now initializes the native field base/current
page (scenario0=0), and original banks feed map0's first event pass. This preserves
the party seeds below without promoting them to a battle roster. See
[FIELD_RUNTIME.md](FIELD_RUNTIME.md) for the executed prefix and current next task.
Historical counts and next-step notes below describe their original checkpoint.

The native engine now reads scenario records directly from boot_data.dat and
reconstructs the party-seeding portion of InitGameData. This closes one provenance
gap between the character tables and the eventual battle actors. It does not
execute field events or establish formation150's live party.

From FFSeraph:

```powershell
.\build.ps1 -Retail
.\build\Release\ffseraph.exe '..\Android\proper_obb' --inspect-scenario-start
```

The command reads existing assets in place and prints all scenarios' stored
party groups and raw starting map/tile fields. Report: reports/scenario-start.txt.
An empty stored slot prints -1. Stored groups have eight cells; the active battle
slot limit is a separate engine value, not assumed to be eight.

## Source contract

Primary source: Decomp/Functions/libjniproxy_c.c.

- LoadScenarioData (134432) reads the LE section start at boot+4 and the signed
  BE16 count. The native reader bounds it with the following pointer at boot+8.
- Each record contains four unsigned-byte-length strings, 18 common metadata
  bytes, and a 46-byte tail. Inactive records skip the same 46 bytes. Raw strings,
  metadata and tail bytes are retained without guessing the remaining fields.
- Tail+4 is BeforeStory; +5/+6 are the two initial leader IDs; +7 is the active
  party index. Tail+17 is a signed BE16 map ID; +19/+20 are unsigned tile X/Y.
- InitGameData (135010) clears three eight-cell party groups to -1. It selects
  the active group from scenario+0x1a0dc, calls SetPartyMember(0, firstLeader),
  and directly writes the leaders of stored groups0 and1 (135111-135114).
  Preserve that order: when group1 is active, its first assignment is overwritten
  by the second leader. When group2 is active, it retains the first leader.
- The helper reconstructs only those party-array writes. It does not reproduce
  FieldClass control-member/UI side effects, full InitGameData or character stats.
- GetPartyMemberID (136763) reads the selected group. See PLAYER_STATE_PROVENANCE.md
  for the separate InitBtlPlayerParam and member-to-actor dependency chain.

The first selected scenario is zero in LoadScenarioData. TitleSceneInit
(132542-132544) calls InitGameData then ReadStartData and clears E3 mode.
The ordinary New Game selection in TitleScene (131633 onward) uses the scenario
map, reaching FieldMapStart at131837. The e3_param.dat load belongs to the separate
selection0xe branch, not the ordinary New Game branch. No demo data is used here.

## Retail observations

There are16 records. Scenario0 begins at file offset70, selects group0 and raw
map0 at tile0,0. Its seeded groups are:

    group0: [0,-1,-1,-1,-1,-1,-1,-1]
    group1: [4,-1,-1,-1,-1,-1,-1,-1]
    group2: [-1,-1,-1,-1,-1,-1,-1,-1]

Scenario3 selects group1 with leader4. Later records provide traversal checks:
scenario10 has tile1,2; scenario14 has map1, tile4,0 and BeforeStory12.
The Toolkit scenario reader independently agrees with these start-field values;
native party-seeding order comes from the original InitGameData source.

Do not infer a four- or five-member battle party from these leaders. Map0's
startup events can recruit, remove, switch or reposition members before a battle.
No Actor is constructed from partial character-stat probes by this command.

Update in 0.1.18: FieldMapStart passes layer -1 and LoadMap substitutes the map
default. Native map 0 metadata establishes default tile (1,1), direction 0;
the scenario's raw (0,0) is not the resulting spawn. The static candidate route
and remaining field-execution boundary are documented in FIELD_EVENTS.md.

## Validation and next step

279 checks pass:226 synthetic and53 retail. New contracts cover signed map IDs,
unsigned title lengths, long-title cursor alignment, truncated section/string
handling, invalid leader/group references and party assignment order. Five retail
checks cover the16 records, leaders, initial empty cells and late record fields.

Next execute the candidate map0 entry event chain's conditions, calls and waits
to establish party changes. In parallel dependency terms, SetJobStatus final derived
fields must be completed before player combat actors can consume their stats.
The rendered preview remains unchanged by this milestone; combat is not playable.
