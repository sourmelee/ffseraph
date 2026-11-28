# Desktop shortcuts and controller chords

Controls now exposes all function-key actions, including the existing
name reset, artwork selection, desktop display and debugging actions,
and screenshots. Gameplay inputs and host actions dispatch through the
same keyboard mapping. Controller shortcuts take two buttons and dispatch
once per press. The input resolver waits up to three polls for a registered
pair, delivers short standalone taps, and preserves a standalone press
after it has already been delivered. A completed chord consumes its
constituents until they are released.

The named format reads legacy version 1, the main branch's version 2 with
Dash, and the archived launcher's version 2 with function-key bindings.
The controller menu accepts the two-button chord when both buttons are
released. Delete clears a chord. F12 writes to the game installation's
`screenshots` directory.

The Windows frontend confirmed a remapped fullscreen shortcut and its
restored window state. The native controls test covered staggered chords,
short taps, late second presses, and both version 2 migration paths.
Those tests and the archived checkpoint suite passed. Controller input
was exercised through simulated XInput button samples.
