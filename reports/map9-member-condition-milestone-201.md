# Field member conditions in 0.1.201

Field opcode `0x12` now sets or clears a signed 16-bit status mask on
one active-party member or every occupied slot. It uses the original
unsigned character operand and optional bank-2 lookup. The repair
flag raises a member at zero HP to one if neither Stone nor KO
remains. When Stone or KO remains, it clears the original conflicting
status bits and sets KO members to zero HP. The condition command
preserves MP. The existing party-join repair uses the same
low-level condition update.

FFOracle `6352ff8` specifies the operation in `ffd/field/party_ops.py`.
All 35 condition cases from the existing frozen ARM fixture matched
the projected member images and party selection. The import remains
pinned to FFOracle `35d1207868f7ef3b072d0d529b5b08a56b4bdb96` and
`field_op_vectors.json` SHA-256
`e400d35a5e2a6d925bc324f8f730a5d64ebdd57a13ad9faf0d4ca8f090be8206`.
The 50 existing FullHeal projections and all five selected Release
tests passed. The new checks exercise signed masks, indirect and
duplicate selectors, unowned requests, and retry after a failed
persistent member lookup.

## Campaign replay

The 0.1.200 Map 9 stop at frame 104464 reproduced fingerprint
`6879907964666415227`. The retry used the original successful prefix
`2494035787990838143`. The authored condition cleared KO from all
five persistent party members and raised each from zero HP to one.
The following FullHeal restored each member's HP and MP in the same
tick. The probe compared the complete records at both boundaries.

The next stop is opcode `0x61` (`SetConnect`) at event 1, block 10,
offset 327 on Map 9, still at frame 104464. It opens the original
chapter access prompt with scenario 0 and type 0. FFOracle's current
event VM contract classifies the connect mode as preservation-only.
The ordinary campaign replay establishes that its chapter access
path is needed here. The new stop replayed with fingerprint
`17563843589501783797`. Logs and checkpoints are under
`build/member-condition-201/live`.

All nine live save files matched their starting hashes. The battle
census and Debug ability sweep were skipped for this field milestone.
