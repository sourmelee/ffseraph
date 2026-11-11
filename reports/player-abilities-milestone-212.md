# Player abilities in 0.1.212

Starting FFSeraph commit `af3fd00` (0.1.210), branch `feature/player-abilities-tent`.

## Result

**86 of the 97** player abilities that stopped in the Debug-party sweep now
complete (72 in 0.1.209, 14 more here); 11 still stop at a named boundary.

| Owner | Original routine | Evidence | Confidence |
|---|---|---|---|
| BSC `0xdc` / `0xdd` SHOW / HIDE: the scene object's draw byte (+0x8e) for selector 0 / 1 / 2 / 3 / all | `BattleScriptExec` (libjniproxy.so_new.c:76768) | decompile; FFOracle `bsc_exec._show`; decode test | HIGH (selector 3 MEDIUM: the decompile's target list is read as BC+0x7e9c) |
| BSC `0xfa` / `0xfc` EVENT_START_ON / _OFF: act bit 24, then `SetChrWaitAnim` (status display hidden while set) | `BSC_SetEventStartParam` (c:103487) | FFOracle `bsc_exec.set_event_start_param`; decode test | HIGH |
| Battle effect layers on btlanm bank 5: image list second half-word → `mon{id}_0` (< 0x200) or character image; key 0x5000000 \| id | `EffectPlay` (c:85770) | decompile; `summon_effect_canvas` draws 5/4 and 5/5 and releases every reference | HIGH for the binding, MEDIUM for presentation (no ARM raster) |
| Effect cells past their texture sample the edge texel | `MtxTexture::CreateTexture` / `LoadTextureFromPNGFile` set `GL_CLAMP_TO_EDGE` | decompile | HIGH |
| ATK_CAST payloads 9, 49, 51–56, 58–62, 135, 203 | `SetActionMagicAttack` | ARM: 2142 whole-image profiles (was 1554) | HIGH |

## Newly completed (14)

| Spell | Name | Script | Sweep result |
|---|---|---|---|
| 49 | Sylph | 49 | E5 −20 HP (KO); P1 +570 HP |
| 50 | Chocobo | 50 | E5 −20 HP (KO) |
| 51 | Ramuh | 53 | both Hornets KO |
| 52 | Titan | 56 | both Hornets KO |
| 53 | Shiva | 51 | both Hornets KO |
| 54 | Ifrit | 54 | both Hornets KO |
| 55 | Phoenix | 55 | both Hornets KO |
| 58 | Leviathan | 52 | both Hornets KO |
| 59 | Alexander | 59 | both Hornets KO |
| 60 | Diabolos | 60 | both Hornets KO |
| 62 | Bahamut | 61 | both Hornets KO |
| 135 | Dance of Veils | 128 | — |
| 197 | Dark Judgment | 197 | both Hornets −5 HP |
| 203 | Gigaflare | 203 | both Hornets KO |

Names are the Japanese record names translated; the spell / script pairs are
from the magic records' +0x36.

## Still stopping (11)

| Boundary | Abilities |
|---|---|
| `ChrActionExec` action 27 (instant death after payload 44 Death) | Odin, Iai |
| ATK_CAST payload 57 (status removal) keeps its guard | Unicorn |
| Effect animation parse | Argy (`Animation record span exceeds subsection`), Chakra (`Truncated animation entry`) |
| Row change: actor parameter 50 (`+0xa0`, `SetPlayerBasePos`) | Battle Orders, Misty Charge |
| `ACTION magic` from a party actor (`BSC_SetAction` party branch) | Alabaster Veil |
| Singles | Final Thrust (`0x37` STATUS_BITS), Moogle Dance (effect leaves the caster at x ≈ 36,700), Midareyuki (flag bank 5 key 2) |

The `ACTION magic` boundary is also what stopped the user's formation-6 battle
on Map 1 (bank-1 script 848, "Crystal Eye"), so it is the next owner to add.

## Limits

- Summon pictures were checked by eye on one frame of Judgment Bolt (Ramuh
  drawn beside the party). No ARM raster covers bank-5 drawing.
- The sweep Hornets die to almost any hit; statuses on a survivor are covered
  by the payload ARM images, not by the sweep.
- EquipItem (`0x09`) is decoded and ported from the decompile and FFOracle's
  model; the live story has not reached a map that uses it (first: Map 1600).
