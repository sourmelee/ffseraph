# Equipment shop comparison

The Buy list compares equipment against up to five active members, using
their current job sprites. The party stays visible while choosing a
quantity. Equipment shops with mixed stock keep the same list geometry
as the cursor moves between gear and consumables. The comparison uses a
sidebar when the logical UI width permits and a strip below the stock
list in compact layouts. Both layouts keep all eight stock rows and use
their rendered rectangles for mouse input.

Android's `UpdateShopMemberAnimeOfItem` and Mobile's `o.b(int,int)`
rate weapons by displayed Attack and armor, shields and accessories by
physical Defense. For competing slots the original precedence is Better,
Worse, Equal, Equipped, then no mark. FFSeraph labels an ineligible
character explicitly. Among slots with the same rating it shows the
strongest primary change and prefers retaining current gear on ties.
The extra stat lines show tradeoffs on the projected slot. The
calculation uses member copies and does not equip, spend gil, change
inventory or advance gameplay.

The Android ARM probe exercised all five marks, equipped counting on
Buy and Sell, dual-hand priority and a two-handed replacement.
It executed the original comparison routine with controlled eligibility
and stat suppliers. Mobile's rule and priority table were checked in
the original JAR bytecode. The original inputs were
`4c6dec4cec9cb58dddcb85a7dd70e289356d55564902949da2a21844b38ef93e`
(Android ARM library) and
`83bca60ee71ab558e5b700f1abf6971b2e2bd87675ac911bf31e40410a811eb7`
(Mobile JAR). FFOracle's existing transaction cases remain in the
shop contract test.

The archived Lux Armorer quote (frame 13312) rendered at 1536×768
with Android assets. The Weaponsmith (frame 15618) rendered at 720×600
with Mobile assets. From the archived quote, the desktop bought two
shields for 200 gil and showed the updated owned count. The Mobile
replay also closed the shop and returned to the field on Map 503 at
frame 13324. The checkpoints are under `build/lux-shops-170`. Render
captures and the ARM probe are under `build/shop-comparison-270`.

Eight focused Release checks passed across shop and equipment contracts,
field equipment replay, Windows frontend, presentation geometry and
rendering, native saves and archived checkpoints.
