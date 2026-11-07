# FFSeraph 0.1.170 — Lux shops

Field opcode `0x4f` opens a shared shop using the live wallet,
inventory and learned spell records. Its event waits for the normal
menu-close trigger before resuming. Desktop controls use arrows to
select, Tab to switch between Buy and Sell, Enter to confirm and Esc to
cancel or leave. While choosing a quantity, Left and Right adjust it
by one and Up and Down by ten.

The two archived Mobile failures on map 503 recover through their
verified pre-stop states. Both shops render with localized names and
prices.

| Shop | Ordinary-input replay |
| --- | --- |
| Armorer, event 2 | Loaded a checkpoint with a two-shield quote still pending. Buying two Leather Shields cost 200 gil. Selling one returned 50 gil and left one shield and 162 gil. Field control returned at frame 13339. |
| Weaponsmith, event 3 | The 302-gil wallet capped a Knife quote at three. Canceling preserved stock and gil. Buying one cost 80 gil and left one Knife and 222 gil. Field control returned at frame 15643. |

The recovery pairs, input scripts and desktop snapshots are in
`build/lux-shops-170`. The shop checkpoints reproduce their complete
state and reject changed fingerprints. The routes use ordinary inputs
and write their results outside the four player save slots.

The retail census found 178 distinct shop sites and 104 definitions in
each local preview archive after deduplicating identical copies by map,
event, block and packet. The sites include 124 item and 54 magic shop
packets. Both preview archives use the 138-byte Android event format
for these packets. The playable shop UI uses the desktop panels.
Original equipment comparison and party reaction animations are
separate presentation work.

The FFOracle shop vectors at `5ade22871ca2098f5f22f3533d85bf8f736cb5fe`
provide 49 projected original ARM cases for packet decoding, quantity,
price and keyboard-equivalent transaction leaves. The source vector
SHA-256 is
`dc53412703fee542d62180b8ba3aaa8267fedf441d60b2b93a10af3489a571d7`.
Regenerate the synthetic fixture with `tools/project_shop_vectors.py`.
Its SHA-256 is
`0aab16ef72973922747bf75c9fbd118d2dc8d34e318c38ed08d70174e54faec9`.
The integrated keyboard tests also verify side-specific spell learning,
duplicate and unsellable refusals, cancellation, and one-gil sales.

All eight focused Release checks passed. The 4,580-context battle
census matches 0.1.169 and records 67 admitted learned IDs and 111
menu entries.

The Mobile story route now returns from the audience through maps
603, 602, 601 and 600. Walking out of the castle restores control
on the world map at (67, 67), frame 20440, generation 36.
The verified checkpoint is `build/lux-shops-170/castle-exit/route-next.ffs`.
