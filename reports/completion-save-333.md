# Post-credits completion save

Bank 14 Map 1401 event 1 offers to save completion data. It sets the
clear flag (bank 5 bit 12) and writes bank 5 variable 0 to 12 before
opening the numbered save list. The epilogue remains in scenario 14
until its original EndField command returns to title.

FFOracle's save layout and the Android `FieldClass::SetVariable` and
`GameClass::SetGameData` functions show that the original writes
GameClass's story register to save byte 0x13. On load, that register
selects the campaign version of Map 1401. The numbered save gate now
recognizes this completion request and uses that stored bank. No
native save format change is required.

The native-save regression checks the completion flag gate, bank
selection, preserved live epilogue and cold load into the campaign.
The actual post-credits request from File 24 is preserved under
`build/final-24/title-332`.

The replay saved at frame 2807901, cold-loaded in bank 12 on Map 1401,
and reached controllable Map 1651 at frame 2807963 with the completion
flag intact. The original session returned to title at frame 2807905.
Portable File 26 holds the verified completion save. Local replay
evidence is under `build/final-24/clear-333`.
