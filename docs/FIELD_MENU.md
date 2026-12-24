# Original field menu (0.1.109)

Press Esc while the field is idle to open the party menu. Up/Down traverses the
original command order. Select Status, choose a party member, then confirm.
Within Status, Up/Down cycles actual occupied party slots and Left/Right changes
between Stats and Abilities. Esc or Backspace returns; leaving the main menu
resumes the field. P or Start opens the pause menu anywhere (F10 until 0.3.5). (Until 0.3.5, F5 opened
the save slots from anywhere in the field; the player game now saves through
the menu's Save and Quick Save only.)

The main menu shows original localized command names, actual names/jobs/levels,
HP/MP, party sprites, Poison/KO labels and the actual wallet. Stats reads the real
member image: level, EXP/TNL, JP, job progress, HP/MP, derived attributes, attack,
accuracy/evasion/defence/resistance and original equipment-compatibility icons.
Abilities shows the five equipped items, actual command list, innate abilities
and equipped ability slots, including multi-slot continuation ownership.

Items, Magic/Skills, Equipment, Job, Ability, Row, Config, Quick Save and the
original Save screen remain unavailable. Their labels are dimmed; selecting one
produces the original error sound and a clear notice without stopping gameplay.
Desktop load and options remain available through the pause menu (P or
Start; F5, F3 and F10 were removed from the player game in 0.3.5). This
milestone does not change equipment, jobs, abilities or formation.

MenuClass owns separate sprite and system-image resources. Opening does not
replace field textures. Its original opening/closing phases run while field
actors, events and field timers are suspended. Closing releases those owners
and follows the original field-menu return mode and input hold. Status calls the
original SetMemberEquipStatus chain on selection/member changes; this refreshes
computed equipment/passive fields and clears magic scratch caches as the source
does. It does not run SetJobStatus or SetMagicStatus, grant rewards, cure ailments,
or change equipped items.

Keyboard/touch adaptation, Windows font rasterization and opaque blue window
skin are documented desktop seams. Android widget allocation and GPU/font pixel
parity are not claimed. The selected menu/status scalar work, navigation, strings,
layout parameters and compatibility-icon requests have independent native ARM
fixtures. Whole normalized MenuSelectFunc/StatusFunc images exclude only the
outer MenuFunc lifecycle fields; callback service seams are inventoried.

The archived108 checkpoint is verified in full before independently reconstructing
its9115 returned-field prefix for menu tests. Its later poisoned walking step
still stops at the existing walking-poison boundary; this menu milestone does not
bypass it. Other battle/story unsupported boundaries remain unchanged.

[Validation](../reports/field-menu-0.1.109.md).
