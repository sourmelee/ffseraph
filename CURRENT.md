# Current development

## Repository baseline

- FFSeraph **0.3.10** updates dialogue layout, handheld frame timing,
  battle rendering, Vita text and console updates. See the
  [changelog](CHANGELOG.md#0310) and [performance notes](docs/PLATFORM_PERFORMANCE.md).

- FFSeraph **0.3.9** adds games of one's own: the launcher keeps a
  [library](docs/GAME_LIBRARY.md) of `.ffgame` files made with FFArchitect,
  each with its own name, saves, pictures and music, beside Final Fantasy
  Dimensions. It adds a font with Greek and Cyrillic, the
  [Wii U](docs/WIIU.md) and [PS3](docs/PLAYSTATION.md) previews (played in
  Cemu and RPCS3, not on a console), and stand-ins in the phone's style for textures that no scratchpad has. A menu
  opened before the first battle and blank lines in messages work. Played on
  Linux; the library was not run on Windows, macOS or a device. There is no
  0.3.8.
- FFSeraph **0.3.7** polishes the menus: classic menu motion, button
  pictures for the controller in use, touch lists that follow the finger, and
  no cut names. The name screen, World Map, Help and battle results follow the
  menu look, and battle windows and dialogue fit portrait phones and small
  screens. It adds [FreeBSD downloads](docs/FREEBSD.md) for x86-64, ARM64 and
  x86, checked on FreeBSD 14.5 and 15.2 without a screen, and Save Transfer
  announces itself on the network's own broadcast address on FreeBSD and PS4.
  Nothing since 0.3.2 has a confirmed run on a real console.
- FFSeraph **0.3.6** finishes the UI overhaul with the three menu looks
  (FFD, Classic (Advance), Pixel Remaster style) and one Font option: the
  battle windows and lists, the party menu, Options and its pages, the
  title, save lists, pause menu, Save Transfer and shops are laid out per
  look and measured for the screen, small screens and portrait included.
  It adds the Boosts page (EXP, AP and gil rates, battle helpers, save
  anywhere, gifts), dialogue typed at the Config message speed, and a PS4
  crash report. Nothing in it has run on a real console yet.
- FFSeraph **0.3.5** starts the UI overhaul with input: the game's pointing
  hand as the menu cursor with buttons (the bar with touch or a mouse),
  wrapping lists, held-direction repeat and move sounds in every menu,
  battle targets chosen across the battlefield with all-of-a-side past the
  outer edge, a letter-grid name screen, and the party menu and map on the
  top and left face buttons of every controller. It also carries the compact
  party-menu main page for 320×240 and portrait screens. Next: the three
  looks (FFD polished, 16-bit classic, Pixel Remaster style) and menu layout
  redesigns, each approved from before/after pictures.
- FFSeraph **0.3.3** adds the second screen: on the New 3DS touch screen and
  on Android dual-screen handhelds and add-ons it shows a status page, the
  party menu and shops, and the battle windows with taps, plus Swap screens
  and sleep (Options → Graphics).
- FFSeraph **0.3.2** fixes the New 3DS crash (a worker thread overflowed its
  32 KiB stack), writes console crash reports to `ffseraph.log`, gives Save
  Transfer a time limit per step, and adds Options → Graphics (Mobile assets
  by kind, exported to `FFSeraph-data/mobile`), Options → Game data and
  Screen fit (Expanded, Pixel-perfect, Pixel-perfect crop) on every build.
- FFSeraph **0.3.1** shortens console start-up and frame work: the export
  check measures the data once per export, saves and recovery copies use the
  export's identities, large tables are read once, field scripts are shared
  and the field raster is faster with identical pixels. Switch uses its
  printed button letters and Vita keeps the touch controls hidden after a
  button press. [Measurements](docs/PLATFORM_PERFORMANCE.md#console-start-up-and-frame-work-031)
- FFSeraph **0.3.0** is the first release with every supported platform in
  one set of downloads. It adds [PS4 and PS Vita homebrew
  previews](docs/PLAYSTATION.md), played in shadPS4 and Vita3K. Neither has a
  confirmed run on hardware. Drawing without a GPU reuses scaled windows and
  copies only the visible part of pictures.
- FFSeraph **0.2.26** adds [local save transfer](README.md#transfer-a-save-over-wi-fi-or-lan)
  to the SDL player. The existing native save format and compatibility checks
  still apply. The 0.2.24 and 0.2.25 handheld updates optimize export checks,
  field rendering and battle rendering on New 3DS and R36S.
- FFSeraph **0.2.23** introduced experimental console
  builds and optimized ARM64 Linux device builds. See the [R36S performance
  notes](docs/ROCKNIX_R36S.md#graphics-and-performance).
  The [New 3DS preview](docs/NINTENDO_3DS.md) adds a native 32-bit build and
  SD-card diagnostics. [Platform performance plan](docs/PLATFORM_PERFORMANCE.md)
- FFSeraph **0.2.22** adds the [R36S ROCKNIX port](docs/ROCKNIX_R36S.md).
  Other platforms use the 0.2.21 release, which adds a startup updater to
  the shared SDL player.
  The player has two
  matching Config tabs, continuous field audio and a player-supplied Android
  title sequence. The last published preview is **0.2.19**, following the portability merge at
  `6d3f73047ffb2376c104fe6ad9c0b084ca874bb7`. Windows now defaults to SDL.
  Recovery keeps the last intact backup across interrupted resaves. SDL
  restores the measured Windows 16 px session layout, including stop #1519.
  See [portable builds](docs/PORTABLE_PREVIEW.md) and [handoff](HANDOFF.md).
- In **0.2.18**, Linux text began using grid-fitted, monochrome PixelMplus
  with integer scaling and the Windows game font size for menus and dialogue.
- In 0.2.17, Linux began drawing the white battle transition frame before
  the native background is installed and uses the live texture once present.
- In 0.2.16, X began opening the party menu and Y began opening context actions
  on both desktops. Existing control files swap those two physical buttons
  once, including in shortcut chords. Shops show the current context binding.
- In 0.2.15, Linux in-game mouse hit testing began following the adaptive
  field and battle viewport, with first-click activation and keyboard/controller focus.
- In 0.2.14, Linux gained the shared adaptive field and battle geometry.
  Windows and Linux match scene pixels and geometry at 16:9, 4:3 and 5:4
  in the archived field and classic battle comparison.
- In 0.2.13, Linux gained bounded exact sessions
  from loaded native field saves and can resume their prefixes from Stop History.
- In 0.2.12, Linux gained shared automatic-stop bundles, field recovery and
  Stop History through F4.
- In 0.2.11, Linux began showing named save locations, play time, party
  portraits and leader stats from the shared desktop save presentation data.
- In 0.2.10, Linux and Windows began sharing bindings, controller chord
  arbitration and window color preferences. Linux now exposes these from
  Options and the in-game Desktop Config tab.
- 0.2.9 added the SDL desktop with shared ordinary native saves.
- The 0.2.8 Windows menu checks cover 16:9, 4:3 and 5:4.
  Field target cards use roster-order navigation and battle inventory
  layouts share the same centering for presentation and pointer input.
- 0.2.7 added remapped prompts and consistent Back behavior.
- 0.2.6 added Desktop Config and contextual vehicle Confirm.
- 0.2.5 set one five-slot party partition across the battle runtime and field
  encounter setup.
- In 0.2.4, Auto and Run began using the five active battle
  slots when the roster includes reserves, fixing stop #1506 on Map 1001.
- 0.2.3 added window color presets and a four-corner RGB
  picker accessible from Options and party Config.
- 0.2.2 added the M/X Auto and Run battle menu.
- The 0.2.1 controls milestone added console defaults, a gameplay pause,
  world-map and minimap shortcuts, and LT + RT artwork switching.
  See [the control reference](README.md#play-the-campaign).
- The 0.2.0 campaign milestone remains verified. The
  final battle, credits and completion save are verified from File 24.
  [Release and stop #1492](reports/campaign-milestone-020.md)
- In 0.1.333, completion saves reload into the cleared campaign.
  [Completion save](reports/completion-save-333.md)
- In 0.1.332, the copied File 24 route defeated Chaos Elgo, played the
  epilogue and credits, and returned to title. File 25 resumes just
  before the final boss.
  [Credits and title evidence](reports/ending-credits-332.md)
- In 0.1.331, event-only screen effects run through the
  original field controller lifetime. [Epilogue evidence](reports/epilogue-effect-331.md)
- In 0.1.330, Chaos Elgo's background effect renders.
  [Final battle drawing and File 24 route](reports/chaos-elgo-background-330.md)
- In 0.1.329, rotated field animation parts render in
  both camera modes. [World of Nil stop and File 24](reports/nil-rotated-parts-329.md)
- In 0.1.328, field effects bind and release the held
  fullscreen tint used in Castle Avalon's ice wing.
  [Original draw and campaign replay](reports/avalon-ice-tint-328.md)
- In 0.1.327, party member selection and Row gained reserve navigation.
- In 0.1.326, field script press and repeat queries
  use the original input masks. [Lufenia stop and input evidence](reports/field-script-keys-326.md)
- In 0.1.325, Quick Save and idle recovery preserve field
  actors and their command queues. This fixes the Heliogabalus escape-deck
  reload hang. [Resume format](docs/NATIVE_SAVES.md#idle-field-resume-actr-01325)
- In 0.1.324, field effects fall back to their base data
  for out-of-range variants, and the Mysidia Fang Point window uses the
  adaptive UI. [Field effect and currency evidence](reports/field-effect-and-counter-324.md)
- Automatic field recovery can resume from a recent idle native save even
  after the bounded exact recording expires. [Recovery rules](docs/AUTOMATIC_CAPTURE.md)
- Nine of the eleven historical formation frame caps now leave battle in
  prepared lab runs. Two passive formations still reach the cap. The
  sweep now prioritizes dialogue input and records terminal battle state.
  [Frame-cap triage](reports/battle-formation-frame-caps-322.md)
- The W-Item lab verifies both selections, precise inventory payments,
  and the last-stack case. Cocytus completes its battle script when the
  formation sweep includes all five members it addresses.
  [W-Item and Cocytus evidence](reports/battle-w-item-cocytus-322.md)
- In 0.1.322, Call completes through the learned-action
  condition and the existing child action scheduler. [Call evidence](reports/battle-call-322.md)
- In 0.1.321, Throw completes for all 103 retail choices in
  the controlled battle sweep. [Throw evidence](reports/battle-throw-321.md)
- In 0.1.320, actor-attached status icons follow their battlers
  during back attacks. [Battle draw contract](docs/BATTLE_RENDER.md#native-drawing-seam)
- In 0.1.319, the five remaining gated enemy spells now run through
  the shared battle engine. [Live turns and ARM comparisons](reports/enemy-spell-followup-319.md)
- The [player menu sweep](reports/player-menu-sweep-319.md) reached all 211 learned spell IDs
  and all 17 ordinary battle items. These later milestones clear the two
  submitted-action stops found by that sweep.
- In 0.1.318, item-dependent field events consult the active inventory.
  [Map 700 replay and coverage](reports/field-item-appearance-318.md)
- In 0.1.317, the [Map 1211 field effect](reports/nested-field-effects-317.md)
  uses the same coordinated screen effect owner as the other nested animations.
- In 0.1.316, the [portable launcher](launcher/README.md)
  remembers verified imports and lets players choose individual Mobile textures.
- In 0.1.315, [enemy spells and the formation sweep](reports/enemy-spell-admission-315.md):
  1,871 retail formations swept; stops fall from 114 to 2.
- 0.1.314: The portable launcher defaults to its local
  import. The audited Android 1.1.9 and 1.2.0 extracts share native saves.
  [Android save compatibility](reports/android-save-compatibility-285.md)
  Use `git rev-parse HEAD` for the current commit.
- The converter consumes FFOracle **0.60.0** at
  `65241d4fc4b5e47d958f4172ae90cc9be5b3eddd`. This is separate from the
  gameplay and presentation contract pins. FFOracle stays read-only.
  Adopted circle authority remains
  `a8b7fe7054478d259ec2dbe4f6a356b80e242215`.
  Corrected FillCircle contract labels and an explicit native GL color test;
  its existing graphics model was already correct. Camera authority remains
  `52b77fd52e7ba1e5c389b61d50e22796eefc70f8`.
  The camera projection, original ARM vectors and corrected opcode layout
  are adopted separately from older gameplay/presentation pins.
- No push. Existing worktrees and all 36 protected player/Debug save hashes
  are preserved.

The [equipment shop comparison](reports/equipment-shop-comparison-270.md)
adds retail ratings, current job sprites and adaptive stock/party layouts.
The desktop menu panels now expand into the [adaptive viewport](docs/PRESENTATION.md#ui-layout-and-scale).
The 0.1.271 checks passed for the frontend, saves and historical replays.
Local captures at 16:9, 4:3 and 5:4 are in `build/menu-screens-271`.
The [battle UI scaling assessment](reports/battle-ui-integer-fit-294.md)
compares the independent Adaptive HUD with a single integer-fitted frame.

## Campaign checkpoint

**Portable File 24** starts just before Elgo's first final encounter at
Map 1699, tile (12,13), frame 2704944, from a copy of the player's
automatic recovery. [Reproduction and route](reports/nil-rotated-parts-329.md)

**Portable File 22** continues the player's File 1 at the Dark Gate save
point, Map 300, tile (18,41), frame 2545154 in story bank 12. Castle
Avalon, Despair, Suffering, and Anguish are clear. The party is fully
restored. The northwest portal leads to Misery.
[Campaign route and evidence](reports/campaign-void-328.md)

**Portable File 21** now contains the player’s newer save. The
previously published checkpoint was at the Castle Falgabard rift save point,
Map 1201, tile (13,20), frame 2264860 in story bank 11. The reunited
party has the airship and five pieces of Dark Matter. All eight
members have full HP and MP. Android and Mobile cold loads matched
and rendered. Return to the airship and continue to Gardenia.
[Campaign route and checkpoint](reports/campaign-dark-matter-326.md)

**Portable File 16** continues File 15 at Map 1010, tile (11,26),
frame 2047378 in story bank 10. Nacht retrieved the Rosetta Stone and
learned Lufenian, Sol learned Holy, and the two parties' story returned
to Nacht for the Lufenian temple. The second jewel is collected and
awaits registration at the Map 1001 panel. Android and Mobile cold loads
matched and rendered. [Campaign route](reports/campaign-lufenian-temple-325.md)

**Portable File 15** resumes story bank 10 at Map 500, tile (29,14),
frame 1932380. The copied route passed the Shango encounter, escaped the
Heliogabalus and continued with Nacht's party into the World of Light.
The save reloaded and rendered with the portable Android extract. The
older direct escape-deck checkpoint omitted the staged actors. Version
0.1.325 verified the scene from a new native quick save with that state.
[Route and reload evidence](reports/campaign-heliogabalus-324.md)

**Portable File 13** continues File 12 on story bank 10. The active
party is at full HP in Aulë, Map 300, tile (35,39), at frame 1856722.
The native save reloaded and rendered with the portable Android
extract. The next mandatory trigger from this file remains open.
Separately, Formation 71 and its post-battle field event passed on a
copied campaign checkpoint.
[Recovery and campaign verification](reports/field-recovery-and-campaign-323.md)

The recorded Map 1211 automatic stop #896 reaches the next battle at frame
1741080, and #897 resumes and renders the field after the failing instruction.
[Continuation evidence](reports/nested-field-effects-317.md)

**Portable File 11** loads on the Chapter 4 world map, story bank 9, tile
(80,107), frame 1700807. Android 1.2.0 and converted Mobile both loaded
and rendered it and reached persistent fingerprint `12111950915435687800`
after 42 ticks. It was
used as the starting point for the Chocobo Forest collision investigation.

**Portable File 10** resumes after Styx at Castle Burtgang, Map 1110,
tile (14,3), frame 1619466 in Chapter 3, story bank 8. The four active
members have full HP and MP. Both asset sets loaded and rendered the
file and reached persistent fingerprint `9766857938397375680` after 42 ticks.
The escape reaches Shango's duel. In Formation 158, Voltage Cross now runs
to completion and KOs Gawain. The next confirmed stop is a retained effect
texture binding during battle teardown. [Replay evidence](reports/burtgang-voltage-cross-307.md)
0.1.310 finalizes effects still bound at BattleSceneEnd, as `ReleaseEffectWork` does, so that
stop is retired; the owner verified on Windows that the duel continues from the stopped session.
[Teardown evidence](reports/battle-teardown-background-310.md)

**Portable File 9** starts before Styx at
Castle Burtgang, Map 1141, tile (11,33), frame 1610256. The party defeated
both wing bosses, pulled both seals and opened the central bridge. All five
members have full HP and MP. Both asset sets loaded and rendered the save
and reached persistent fingerprint `17728804638570273941` after 42 ticks.
Version 0.1.305 fixes Styx's Siren Song (spell 469) and clears the encounter
on both asset sets. [Siren Song evidence](reports/burtgang-siren-song-305.md)

**Portable File 8** starts at Castle Burtgang, Map 1110, tile (14,11),
frame 1583058 in Chapter 3, story bank 8. The party won Formation 151,
reunited with Sarah and recruited Gawain. All five members have full HP
and MP. Android 1.2.0 and converted Mobile load and render the save and
reach persistent fingerprint `14249549084135329842` after 42 ticks.
[Castle route and checkpoint evidence](reports/gawain-third-bag-304.md#castle-burtgang-checkpoint)

**Portable File 7** starts at the Mt. Wells camp, Map 707, tile (4,6),
frame 1526460 in story bank 8, after Vata and the camp scene. All four
active members have full HP and MP. Both asset sets loaded and rendered
the file and agreed on persistent fingerprint `6810076654129335723` after
42 ticks. The south exit starts the flashback. Version 0.1.304 completes
its three battles and returns to Map 707 at (6,7), frame 1534512, on both
asset sets. [Flashback and save evidence](reports/gawain-third-bag-304.md)

**Portable File 6** continues the File 5 route at the Mt. Wells save point,
Map 705, tile (7,25), frame 1518703, story bank 8. The party defeated
Formation 16, crossed to the next cave and finished the save-point
tutorial. Sol, Sarah, Aigis and Dusk have full HP and MP. Both asset sets
loaded and rendered the file and agreed on persistent fingerprint
`3566220806096206041` after 42 ticks.
[Mt. Wells battle and checkpoint evidence](reports/mt-wells-random-ally-303.md)

**Portable File 5** starts in *Pride Regained*, Chapter 3, at Map 101,
tile (8,8), frame 1492176 in story bank 8. Sol, Sarah, Aigis and Dusk have
full HP and MP. Both asset sets loaded and rendered the file and agreed on
persistent fingerprint `1646053445768229609` after 42 ticks.
[Asmodai and transition evidence](reports/asmodai-upheaval-301.md)
The chapter prompt in Map 805 also writes an ordinary save. Both asset
sets can reload it and reach *Pride Regained*.
[Chapter save evidence](reports/pride-regained-native-save-302.md)

**Portable File 3** continues the File 2 route in Chapter 3, at the Imperial
Camp command hall, Map 507, tile (9,21), frame 1467680. All five party members
have full HP and MP. Both asset sets loaded and rendered the file and agreed
on persistent fingerprint `14387955229800375415` after 42 ticks.
[Route and rear-exit evidence](reports/imperial-camp-map-options-300.md)

**Portable File 2** is the current player source at Map 1, tile (107,51),
frame 1342122 in Chapter 3. Its copied route visited Gardenia, won
Formation 157, delivered the Sand Pearl and exchanged the Gear for the
Pickaxe. The 0.1.298 fix clears the casino entrance on both asset sets.
[Route and exact replay](reports/gardenia-casino-animation-298.md)
The 0.1.299 fix clears the prize counter on both asset sets. The copied
route traded the prizes in the slums and earned the fourth resident's trust.
[Text and campaign evidence](reports/gardenia-casino-item-text-299.md)

**Portable File 29** starts in Chapter 3, *A Dance with Death*, on Map 1,
story bank 7, tile (86,43), frame 1336019. Nacht, Diana, Alba and Glaive
have full HP and MP. Both asset sets load and render the ordinary file.
It comes from the exact continuation of the healed File 1 route through
Formations 120, 122 and 123 and the chapter transition. See the
[battle and save evidence](reports/heliogabalus-chapter-return-297.md).

**Portable File 1** is the active player checkpoint at Map 1124, story
bank 6, tile (3,5), frame 1317599. A healed copy reached Map 1125,
completed Formation 120 and returned to the field at frame 1322926 on
both asset sets. The following cutscene now renders effect 4/36 and advances
into Formation 122. Its scripted ending returns to the field, then engages
Formation 123. The 0.1.297 continuation clears that battle and advances
to the File 29 checkpoint above. The original slot remains available.

**Portable File 28** starts on The Heliogabalus B1F, Map 1111, story
bank 6, tile (3,11), frame 1313586. All five party members have full HP
and MP. Android 1.2.0 and converted Mobile load and render the installed
file and reach persistent fingerprint `7519867130251644888` at frame
1313628. The local handoff copy is
`build/heliogabalus-route/heliogabalus-deck-healed.ffsave`,
SHA-256 `458fda49f07796e9625dea06b46aaa6ae3e49c919772d10fded09b26f6859c55`.

The short run starts from the healed File 27, uses the deck crossing
through Map 1105, and activates the four controls on Maps 1103 and 1110.
The installed save carries flags 1:242, 1:243, 1:244 and 1:246. The party
wins Formation 95 twice and reaches Map 1111 through the lower deck.
The ordinary endpoint before recovery is
`build/heliogabalus-route/central-deck/map-1111-route.ffsave`. The
route encounters no engine stop. The eastern exit leads to Map 1112.

**Portable File 27** starts on The Heliogabalus 1F, Map 1103, story bank 6,
tile (25,13), frame 1301934. All five party members have full HP and MP.
The installed file loads and renders with Android 1.2.0 and converted
Mobile assets. Both reach persistent fingerprint `15554815761244521962`
at frame 1301976. The local handoff copy is
`build/shipyard-elevator/heliogabalus-handoff-healed.ffsave`,
SHA-256 `f14841a51fabf633ec03a35d00e56de02eff922ce99c9a7078d1613b53195c9c`.

The short run starts from the healed File 26, selects Heliogabalus in
the elevator, completes the arrival scene, and wins Formation 96 after
the security alarm. It uses the now-open door to Map 1103. Its ordinary
endpoint before recovery is
`build/shipyard-elevator/guard-door/map-1103-route.ffsave`. The handoff
heal changes only the five active members' recovery fields. The route
encounters no engine stop.

**Portable File 26** starts in the Shipyard, Map 1005, story bank 6,
tile (7,13), frame 1297399. The 0.1.293 run resumed the player's exact
Wild Dance stop, won the battle, healed the party and switched on the
elevator. Both asset sets load and render the ordinary file and settle at
persistent fingerprint `11732381501083064077`. The local copy is
`build/shipyard-293/argy-aftermath/map-1005-talk.ffsave`.
[Map 1005 fixes and replay evidence](reports/shipyard-vata-293.md)

**Portable File 25** starts at Shipyard: Upper Level, Map 1002, story bank
6, tile (15,11), frame 1219867. All five members have full HP and MP.
Android 1.2.0 and converted Mobile assets load and render the installed
file and agree on persistent fingerprint `13392782324268774739` at frame
1219909. The handoff copy is
`build/route-bank6-ashmonte/factory-handoff-healed.ffsave`,
SHA-256 `7e3d9451df3618c854e8c1b1dd1039b3083a3e81996bba240be104b4ec06fec3`.

The route starts from the healed File 24, pays for rest at Fabrica's
inn, completes the overnight and cave entrance scenes, and wins Formation
72. Its unedited endpoint is
`build/route-bank6-ashmonte/factory-1002/map-1002-route.ffsave`. The
handoff heal changes recovery fields for two party members. The run
encounters no engine stop. The north-facing door behind the party
returns to the Top Level, and Map 1002's lower exits lead to Map 1003.

**Portable File 24** remains available in Fabrica, Map 800, story bank 6, tile (38,37)
at frame 1205576, after Argy's flower scene. All five members have full HP
and MP. Android 1.2.0 and converted Mobile assets load and render File 24
and agree on persistent fingerprint `9517198602913917860` at frame 1205618.
The handoff copy is `build/route-bank6-healed/fabrica-handoff-healed.ffsave`,
SHA-256 `2fe85ca95a88292055af63deff95485f6f06955c1676c97ed26affd670922202`.

The route applies the existing Full Heal operation to a copy of the
Map 500 save before retrying. It wins Formations 35 and 155, enters
Fabrica and completes event 30 through normal inputs. The unedited
endpoint is `build/route-bank6-healed/fabrica-east-npc/map-800-talk.ffsave`.
The handoff heal changes only the five active members' HP, MP and status
fields. The short run encountered no engine stop.

For subsequent passes, recover the active party first and make a short
headless run from the latest playable save. When a stop appears, preserve
the exact preceding session and verify its smallest shared fix. If a
short pass turns up no stop, copy the latest verified ordinary save to an
empty portable slot for manual play and record its location and provenance.

The previous copied route cleared the Toadsong stop in Formation 36 and
continues through Hierro Cave to **Map 500, story bank 6, tile (17,6),
frame 1198345**. Both asset sets load and render the ordinary file
`build/route-bank6-292/hierro-500/map-500-route.ffsave`, then settle at
persistent fingerprint `285652994255057447`.
[Toadsong and Hierro Cave evidence](reports/hierro-toadsong-292.md)

The previous copied route recruits Argy, reunites the party in Ashmonte,
and reaches Hierro Cave through Mathel.
[Guest appearance and campaign evidence](reports/guest-appearance-291.md)

The previous copied route cleared the two Mt. Gulg formations, the Dark
Knight reward and the story-bank-6 initializer. Its cross-checked save is
`build/event-audit-287/party-memory-retry/map-1-route.ffsave` at World Map 1,
tile (47,101), frame 1128973.
[Story bank 6 evidence](reports/field-party-memory-290.md)

Both story-bank-5 copies cleared Castle Falgabard, defeated Dundoth, won
the passage guard battle and completed the Empire’s energy-harvesting scene.
Both end at **Inside Mt. Gulg 1F, Map 806, (15,36), layer 0, frame 1065388**.
Exact restore fingerprint **4027635362102934078** and cross-asset ordinary
reload fingerprint **7026844599108904753** agree at their respective frames.

- Ordinary file for desktop play: `build/falgabard-282/{android,mobile}-audit-volcano-exit/map-806-route.ffsave`
- Exact headless session: `build/falgabard-282/{android,mobile}-audit-volcano-exit/map-806-route.session.ffsave`

The route uses successive copied saves and inherits 20× rewards.
[Castle Falgabard and Mt. Gulg evidence](reports/falgabard-passage-282.md)

### Earlier Graham recruitment

Both story-bank-5 copies defeated Hecatoncheir and completed Graham’s
recruitment. The ordinary save is in **Cave of Dread, Map 403,
(15,23), layer 0, frame 999817** with persistent fingerprint
**6835708929505575108**. Graham occupies the fifth party slot and
story flag 1:103 is set. Both survive cross-asset reload.

- Ordinary file for desktop play: `build/falgabard-route-279/{android,mobile}-gate-victory/continued.ffsave`
- Exact headless session: `build/falgabard-route-279/{android,mobile}-gate-victory/continued.session.ffsave`
- Original Curse Breath stop: `build/falgabard-route-279/{android,mobile}-save-point-battle/stopped-session.ffsave`

See the [Curse Breath and Graham route](reports/curse-breath-282.md).

### Earlier Cave of Dread entrance

The copied story-bank-5 route leaves Aulë, clears the Outcast encounters,
and enters **Cave of Dread, Map 403**. Both asset sets reach **(27,30),
layer 1, frame 986183**, and cross-load the ordinary save.

- Ordinary file for desktop play: `build/falgabard-route-279/{android,mobile}-cave-exit-281/map-403-route.ffsave`
- Exact headless session: `build/falgabard-route-279/{android,mobile}-cave-exit-281/map-403-route.session.ffsave`
- Original Formation 39 stop: `build/falgabard-route-279/{android,mobile}-cave403/stopped-session.ffsave`

See the [Outcast and Cave of Dread route](reports/outcast-cave-281.md).

### Earlier Kokkol audience

The party delivered Queen Cilque’s missive to Kokkol in **Aulë, Map 301,
story bank 5**. The Android and Mobile routes passed Kurgis, Umberwood,
and the northern Dark Knight scene. Both reached **(10,6), layer 0,
frame 965180**, persistent fingerprint **12756791404076123193**. Quest
flag 1:224 survives ordinary reload on either asset set.

- Ordinary file for desktop play: `build/dwarf-route-279/{android,mobile}-chief/map-301-talk.ffsave`
- Exact headless session: `build/dwarf-route-279/{android,mobile}-chief/map-301-talk.session.ffsave`

See the [Kokkol and Umberwood route](reports/kokkol-route-279.md).

### Earlier gryphon landing

The copied post-Styx route leaves the Underwater Temple, completes the
scripted ending of Formation 149, receives Queen Cilque's missive, and
lands on **world Map 1, story bank 5**. Both asset sets reach **(48,101),
layer 0, frame 949020**, with persistent fingerprint **2695123603336257718**.
Ordinary saves reload in both directions across Android and Mobile.

- Ordinary file for desktop play: `build/app-flags-279/{android,mobile}-gryphon/continued.ffsave`
- Exact headless session: `build/app-flags-279/{android,mobile}-gryphon/continued-session.ffsave`
- Reproduced 0.1.278 Map 1201 stop: `build/temple-return-278/{android,mobile}-burst/stopped-session.ffsave`

The [temple return and gryphon route](reports/temple-return-279.md) originally
closed the Map 1201 chapter-ending save page and saved after landing.
The [chapter save verification](reports/chapter-save-280.md) now covers
writing an ordinary save at the prompt and loading it with either asset set.

See the [Styx victory and reunion route](reports/styx-reunion-272.md) and
the [statue puzzle and Styx approach](reports/temple-styx-route-271.md).
The [previous route](reports/temple-temptation-269.md) retains the exact Map
1009 endpoint and Temptation stop evidence.

### Earlier Bubbly Water checkpoint

Normal inputs complete the Gypsy scene, Formation 88 and the Bubbly Water
award on Map 801. Android and Mobile produce identical endpoint state.

- Ordinary: `build/map-camera-254/faerie-battle/bubbly-water.ffsave`
- Exact bounded session: `build/map-camera-254/faerie-battle/bubbly-session.ffsave`
- Frame **891738**, position **(27,23), layer 0**.
- Persistent fingerprint **7949714096542159657**;
  exact runtime fingerprint **7270567208659901932**, RNG draws **205511**.
- Flag 1:229 is set; temporary battle flags clear. The award is represented
  by story state, with unchanged inventory bags. Formation rewards add
  120,000 gil under inherited 20× rates. Reloads duplicate neither award nor
  rewards and preserve members, bags, gil and bank state.

These are copied native-save continuations, not an uninterrupted
retail-difficulty playthrough. No flags, items or rewards were injected.
The exact session uses headless text layout 10, not the desktop GDI layout.
Use the ordinary file for interactive continuation. Local drivers/logs and
hashes are in [the milestone](reports/map-camera-milestone-254.md).

## Verification and limits

- The retail event inventory covers the local Android 1.2.0 import and six
  Mobile scratchpads. It records decoded event and battle entries, candidate
  dispatch gaps and observed headless blocks with their source offsets.
  [Inventory, campaign evidence and priority queue](reports/retail-event-inventory-288.md)

- The portable Android 1.2.0 import now uses the sample intervals retained
  in its original OBB. Existing imports restore those intervals beside
  their asset folder while preserving save and asset fingerprints.
  [Portable playback evidence](reports/portable-music-loops-287.md)

- The Inside Mt. Gulg stop `#761` replays from its exact pre-stop file.
  The same event clears reported stop `#760`. The route returns to
  controllable Map 808 at frame 1109275.
  [Map 808 effect and replay proof](reports/map808-effect-286.md)

- The installed portable launcher loaded File 23 at Inside Mt. Gulg 4F
  from its local 1.2.0 import. Twenty-four native saves restored and
  rendered on 1.2.0. A new 1.2.0 file reloaded on both asset versions.
  [Cross-version save evidence](reports/android-save-compatibility-285.md)

- With the portable folder selection absent, the 0.1.283 package fell back
  to the imported data. The 0.1.284 package matched the original numbered
  files to the checkout's extracted Android data on first launch. The
  installed launcher’s Play button passed that folder to the native game.
  Load Game opened the original File 22 at Mt. Gulg: Station 5, paused at
  frame 1040666. All 78 files in the portable and Release save directories
  retained their SHA-256 hashes.

- The portable save set expects game data `6dc8a8b544445e17`. The previously
  selected imported base was `14c8a8c6dd5661df`, with a different system
  message table and audio. All 23 native files restored and rendered in
  the save probe. Slot 22 reproduced frame 1040666 on Mt. Gulg: Station 5
  (Map 812) with runtime fingerprint `12629324128096478967` and 244678 RNG
  draws on either asset set. The Windows save-menu regression covers
  fixed-width load, continued exact recording and unknown-layout rejection.
  Original file hashes match across both local save directories.
  [Portable save setup](launcher/README.md)

- The portable build at `e8f32982d1de650de89aef5d6e2abe223555e20a`
  compiles the Release game and packages the pinned Oracle converter.
  An in-place build retained all 38 portable save hashes. The packaged
  GUI found six scratchpads, checked a copied save and launched the native
  frontend test. Ten launcher unit tests and the Release title frontend
  CTest passed. [Windows launcher workflow](launcher/README.md)

- Checkpoint comparison reconstructed a bounded Hornet battle bookmark and
  displayed its live party vitals alongside the field bookmark. The Windows
  test preserved the active runtime and both source files. The two archival
  pre- and post-Styx comparisons matched, including one party slot change,
  16 equipment changes, and two story flags.

- The manual issue report matches the last presented field frame pixel for
  pixel after opening Debug Tools. The retail Hornet battle test retains its
  screenshot and current wait without changing the game state or recording.
  The capture contract covers input rotation and PNG failure recovery.

- Retry Bookmarks reopened the saved Hornet battle paused at its verified
  fingerprint after the test advanced the live fight. The Windows test also
  checked cancellation and duplicate names, then opened the Android field
  bookmark with Mobile assets and matched its persistent fingerprint.

- The Battle Inspector opens during retail Formation 4, hides enemy stats
  by default, and preserves the live battle fingerprint and suspend journal.
  The archived Styx fight on Android and Mobile reported a miss and a
  six-MP spend, then matched the original frame 938044 state and RNG.
  Recent Actions reports changes observed between ticks and uses the game's
  result flags for misses, reflection, and barriers.

- Stop History passes the capture, Windows frontend and historical
  checkpoint tests. A pinned native prefix survives rotation, and a
  pinned legacy prefix opens paused at its verified fingerprint.

- The Story Inspector shows the walk-on exit 14 tiles south of the
  post-Styx checkpoint on Android and Mobile. The read-only field contract
  and Windows title frontend tests pass. Opening and closing the inspector
  preserves the live field fingerprint and RNG.

- The 0.1.266 [battle observation](reports/capability-observation-266.md)
  runs 4,580 fixed-entry contexts with the shared-action probe.
  CTest groups now separate contract, retail, replay and frontend tests.

- 0.1.266 defers Mobile overlay decoding in Android mode. Measurements and
  rendering scope are in [desktop presentation performance](reports/presentation-performance-266.md).

- 0.1.265 writes a bounded `stop-NN-before.ffsave` after a stop in a native
  session. When the 12,000-input window is exceeded, map-entry recovery and
  diagnostics remain available.

- 0.1.264 shows the selected game data and verifies the overlay against that
  base. **Check save…** compares native-save game data fingerprints. A copy
  of Save 19 matches `6dc8a8b544445e17` and differs from the newer import
  (`14c8a8c6dd5661df`). FFSeraph restored and rendered the copied save on
  Map 507. Ten launcher tests and the archived checkpoint suite passed.
  The standalone converter and launcher were exercised from a fresh package.
  See [launcher setup](launcher/README.md).

- 0.1.263 adds configurable function-key actions and two-button controller
  shortcuts. See [desktop controls](reports/desktop-shortcuts-263.md).

- 0.1.262 separates artwork from the game-data directory. The copied
  portable saves identify the established Android and Mobile asset set.
  See [live artwork and save recovery](reports/live-artwork-262.md).

- 0.1.261 restores automatic asset discovery and a standalone Windows
  launcher. The converter runs as a separate executable and no JAR is
  needed for the startup artwork profile.
  See [the launcher correction](reports/standalone-launcher-261.md).

- 0.1.260 adds three launcher profiles and a validated FFOracle importer.
  A copied retail import produced **1,040 PNG replacements** with no
  conversion errors. The same native save restored and continued with
  equal fingerprints under Android and hybrid artwork.
  See [launcher profile verification](reports/launcher-profiles-260.md).

- 0.1.259 separates Options help text from the menu rows. Android and Mobile
  snapshots show the full panel. The Windows frontend and archived checkpoint
  suites passed. The [launcher audit](reports/launcher-hotfix-audit-259.md)
  records the proposed integration order.

- 0.1.258 desktop frame probe measured **29.98 Hz**, up from **21.27 Hz**
  with the prior Windows timer. Android's original frame counts and
  the ordinary walk are unchanged. See [field dash and pacing](reports/desktop-frame-pacing-258.md).

- Stop #748 passes from its copied ordinary recovery on both asset sets. The
  rift route reaches Map 900 at frame 867613 and runtime fingerprint
  `18315299318958023028`. This is a separate branch of play from the main
  campaign checkpoint above. See [the stop report](reports/field-effect-depth-257.md).
- Earlier palette milestone: **64 original ARM target profiles**, 32 original
  JVM fire frames and 36 JVM palette cases pass. All **326 Release CTest cases**
  passed across the full run and the focused rerun after correcting four older
  test expectations. See
  [palette evidence](reports/field-palette-selection-256.md).
- Earlier 0.1.255 rendering milestone: **10 distinct focused CTests passed**, including
  both native campfire story routes, and **31 FFOracle tests passed**. Original
  ARM comparisons cover 24 retail controller states / 32 colored circle fans.
  That full 325-test suite was not run at 0.1.255. See
  [campfire evidence](reports/campfire-illumination-255.md).
- Complete starting 0.1.252 baseline: **321/321 CTests passed**.
- Earlier 0.1.254 focused selection: **8/8 passed**; full 322 not run.
- Earlier FFOracle save/event selection: **59/59 passed**, including independent
  C++ native-save interoperability. Earlier 171-case selection and four
  enabled live ARM tests remain separately documented.
- Original regeneration: **256 camera profiles**, **128 weapon profiles**,
  **32 formation-order profiles**, with old evidence unchanged.
- Retail camera census: 101 newly supported packets in 91 bank/map contexts;
  552 packets total, no remaining dispatch-mask gap. Event completion and
  learned-ability admissions are separate; no ability admissions added.
- The exact quest and campfire endpoints now render the player and Alba with
  neutral palettes. Both archived fingerprints are unchanged. Original Mobile
  does not request Android's procedural 6/51 campfire light; both FFSeraph asset
  variants continue using the Android engine. Pixel-perfect whole-scene device
  parity and an interactive route are not claimed.

New suspend captures use `.ffsave` plus required `SUSP` data: native anchor
and at most 12,000 continuation inputs. This is bounded reconstruction,
not direct serialization of every runtime owner. Legacy readers/fixtures
remain, including `.ffs` for New Game sessions without a native anchor.

## Next work

1. Extend direct runtime snapshots with explicit owner schemas and
   restoration tests; retire older writers after equivalent coverage exists.

Original #670 snapshot, continuous normal-difficulty campaign proof, complete
direct runtime snapshots and interactive retail visual comparison remain
outstanding. No new genuine original-behavior RE blocker was found.
