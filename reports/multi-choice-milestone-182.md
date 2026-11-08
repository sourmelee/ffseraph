# Field multi-choice prompts in 0.1.182

Automatic stop #250 was Northern Cave 1F, map 902, event 3 block 4,
payload offset 8736, at frame 85934. Its `0x3c MultiChoiceDialog` packet
supplies four story-text IDs with destination blocks 6, 9, 12 and 15.
Cancel falls through to block 5.

FFSeraph uses the existing choice widget for the authored list. It preserves
the prompt, reads each label through the original single-line story-text
provider, and selects the script branch on the next trigger pass. Longer
lists scroll within the original six-row display area. The existing Yes/No
path keeps its historical replay state. The multi-choice checkpoint also
records the selected row, scroll position and pending branch table.

FFOracle's `ffd/field/dialog_ops.py` and the frozen dialog vectors specify
the operands, wait kind 5 and mode `0x20101`. The original
`StartMessageSelect` and `MoveMessageSelect` specify the text provider,
window bounds and selection trigger. `UpdateWait` dispatches the authored
branch. Scanning the Android map packs found 85 distinct command sites with
between two and 26 options.

The captured failed tick verified on the edited Mobile launcher. Retrying
it displayed Weapons, Armor, Sundries and Leave. Confirming Weapons reached
the authored shop block. Back cancelled and restored field control. The four
focused Release checks passed, including the original inn's Yes/No route,
the transported choice vectors, scrolling and branch selection, and title
checkpoint compatibility. The replay and images are under `build/stop-intake-180`.
