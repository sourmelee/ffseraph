# Retail save list in 0.1.233

FFOracle commit `94b763edcf02af689f900c1cd165d3afc747d149` supplies the
save-screen draw model in `ffd/menus/screens_save.py`. The native file
screen uses its layout records from the installed `layout.dat`. Both
asset distributions carry the same records for the list. Rows are 88
pixels high in the 640 × 384 logical view. Each filled row shows the
chapter, location, play time, leader name, level, job, job level or
mastery, HP and MP, and up to five saved party sprites with 48-pixel
spacing. The load and overwrite prompts use the retail side panel with
the selected file, location, time and gil.

Portraits use the retail menu sprite pose and sheet variant, with
FFSeraph's current-job appearance policy. The native save summary derives
party order, member images and wallet from the existing chunks. This
requires no save conversion. File 30, the dedicated Debug file, desktop
keyboard and mouse navigation, and the separate Replay States screen
retain their FFSeraph behavior. The desktop uses its existing window
skin and loads the visible portraits directly. The original animated
cursor, fades and copy-file mode were outside this change.

The Windows frontend test renders the populated list and confirmation,
checks nontransparent portraits, tests the last numbered file, and
verifies that cancellation preserves the current game and selected row.
Native format tests cover older files and the saved party order. The
FFOracle frozen save-screen draw vectors passed. All 24 existing player
and Debug save files matched their previous hashes. The Windows frontend
tests ran with Android assets. The Mobile repeat could not start from the
older Android replay fixture. The Mobile layout and portrait animation
archive match Android byte-for-byte.
