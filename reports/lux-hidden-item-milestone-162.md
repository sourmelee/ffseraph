# Lux hidden-item recovery

Opening Preview 0.1.161 stopped on map 501, generation 21, frame 32016.
The interaction from cell (7, 4) called common event 259 from local event 5.
Common block 52 at payload offset 1418 issued system message 351 for
item 428. The preview's message lookup rejected the system bank.

The field runtime now uses the original bank split. Bank zero reads story
dialogue and its speaker. Nonzero selects the localized system table and
supplies an empty speaker. Temporary variables and item names expand through
the existing nested text parser before word wrapping. The story name parser
keeps its existing checks.

The event then uses WaitMessage `0x78` and AddItem `0x08`. WaitMessage
uses the message-end trigger for its normal form and the scene-pause end
trigger for its alternate form. The original activity test excludes mode 4.
AddItem resolves signed literal or indirect operands into the ten-word
scratch area, calls the persistent bag owner used by battle rewards, and
refreshes inventory-dependent event appearance before the next command.

The diagnostic replay verifies the complete 0.1.161 failure, including the
state after the attempted input, before rebuilding its successful prefix.
New checkpoints include system-message and wait state once those owners
have run. The original player's diagnostic and save files remain local.

## Authority and corpus scope

- FFOracle `10d02645de06db1880a7a95488c8aeeff42ece88`. The native
  `GetMessageData` and `GetMessageNameData` overloads were checked with
  the original ARM binary. The four selectors 0, 1, 7, and -1 verify
  routing through the story and system owners and the empty system speaker.
  Original binary SHA-256
  `4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`.
- `ffd/text/tokens.py` specifies temporary variables, item names, nested
  substitution, and the empty expansion for unrecognized tokens.
  `ffd/field/dialog_ops.py`, `ffd/field/modes.py` and
  `ffd/field/party_ops.py` specify message waits, scene pause, and AddItem.
  The existing message and field-money CTests consume 12 WaitMessage and
  19 AddItem vectors from the pinned transports.
- A scan of all indexed Android chapter map packs through FFOracle's
  Android event decoder found 204 nonzero-bank SetMessage sites across
  31 chapter/map records. All 11 referenced English message IDs use ASCII
  and at most temporary/item tokens or the original empty unknown token.
  The scan also found 187 WaitMessage sites (108 normal and 79 alternate)
  and 334 AddItem sites (187 literal, 87 indirect item, 7 indirect amount,
  and 53 fully indirect). These counts describe command sites.

## Reproduction

Run `lux_hidden_item_live_story` in the Release CTest suite. The recorded
keyboard route starts from the existing town checkpoint, checks the
localized system message, verifies the item count before and after the
dialogue, retries the same interaction, and returns to Lux. The route
probe verifies the source and final checkpoints and rejects a changed
final fingerprint.

The clean route returned to Lux at frame 15462. Retrying the saved failure
and retrying its separately saved before-state both returned to Lux at
frame 32169, map 500, generation 22. The resulting checkpoints matched
byte for byte. Each route confirmed one addition to the bag, no second
addition on repeat interaction, and stock retained after changing maps.
Opening Preview rendered the item message from the recovered capture.

The battle census matched all 4,580 outcomes against the baseline,
including the complete magic, command, and BSC result arrays. The survey
still has 67 admitted learned records and 111 battle menu entries.
All four player slots and the retained diagnostics passed the preservation
check during replay and the census. A later live Mobile session updated
slot 1 and its rolling diagnostics independently. The original reported
stop and its before-state passed the final hash check.

All 275 Release CTests passed in a clean isolated build containing the
pickup changes and the previous committed source. The separate working
tree edits to the walking preview were excluded from that build.
