# Mounted dash and classic battle layout, 0.1.312

The player control loop can leave a completed walk in place when the next
tile blocks movement in the facing direction. The original motor clamps
its clock to the final interpolation interval. At the desktop dash duration
of two ticks, repeating that final interval can advance the actor by a
tile without a newly accepted move. The desktop input now keeps the
completed short walk at its endpoint and still advances the actor clock
and animation. The new input marker leaves archived dash journals on
their recorded behavior.

A copy of portable File 11 reached Map 1000 and caught a normal chocobo
through the retail event. To isolate the flying mount, a second copy used
an explicit placement in Map 1001, then caught the black chocobo through
the retail event. The retained mounted session starts on Map 1 at
(108,53), frame 1700968. Android and converted Mobile agreed on the
south and east comparisons. Normal riding and corrected dash stopped at
(108,59) and (113,53), respectively. The old dash continued to (108,66)
and (155,53) within the same 240-tick windows. The fix removed all
movement from expired steps. The first accepted dash tile still finished
two ticks earlier. Local comparison logs are in `build/campaign-polish-312`.

The new controller defaults use A for confirm, B for cancel or held dash,
Y for the party menu and X for page-specific menu actions. Existing custom
bindings are retained. The party overview organizes member identity and
vitals into separate columns. The Job and Magic grids remember the
intended column on a short row. New desktop menu inputs carry their
navigation marker separately from the original menu state.

Classic battle presentation shares the scene's integer scale and aligns
enemy, command and party panels. The command pane and pointer share the
same row placement. At 2×, 1920×1080, 1280×960 and 1280×1024 fit the full
frame. The 1280×720 battlefield has 48 physical pixels of vertical crop
in total. The presenter checks the actual drawn combatant rectangles and
fits the whole frame when the crop cannot keep them visible. Display
options still offer the independent Adaptive layout.

Two rendered states of the Hornet encounter, including an open command
panel, kept all combatants visible at the four tested 2× sizes. At 720p
the centred crop removed 24 physical pixels from each edge. The active
command's drawn row and mouse hit matched at every size. Captures and the
active-command matrix log are under `build/campaign-polish-312`.
