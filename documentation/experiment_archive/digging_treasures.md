# Digging Treasure Reference

Tabella stabile dei tesori usati dal minigioco Underground Digging.

La fonte e' Platinum `sMiningObjects[]`, adattata a HGSS:

- sfere Underground escluse, perche' HGSS non ha l'inventario sfere;
- reward dati direttamente nella Bag HGSS;
- pesi singoli, senza Trainer ID o Dex Nazionale;
- peso attivo = massimo dei quattro pesi Platinum originali;
- rocce dure gestite separatamente in `src/field/digging.c`.

## Blacklist

Blacklist base HGSS in `sDigHgssObjectBlacklist`:

- Small/Large Prism Sphere;
- Small/Large Pale Sphere;
- Small/Large Red Sphere;
- Small/Large Blue Sphere;
- Small/Large Green Sphere.

Blacklist progetto in `sDigUserObjectBlacklist`:

- `DIG_OBJECT_ODD_KEYSTONE`.

Per togliere altri oggetti dal pool pubblico, aggiungere il relativo
`DIG_OBJECT_*` a `sDigUserObjectBlacklist`.

## Tabella Attiva

`obj#` e' l'indice Platinum. `NCGR` e `NCLR` sono indici zero-based in
`a/0/5/3`. Le righe con stato `BLACKLIST` esistono nel codice ma non entrano nel
pool.

| Stato | obj# | Oggetto | HG item | dim | peso | NCGR | NCLR |
| ----- | ---: | ------- | ------- | --- | ---: | ---- | ---- |
| ACTIVE | 10 | Oval Stone | `ITEM_OVAL_STONE` | 3x3 | 0 | 59 `oval_stone` | 60 `oval_stone` |
| BLACKLIST USER | 11 | Odd Keystone | `ITEM_ODD_KEYSTONE` | 4x4 | 2 | 47 `odd_keystone` | 48 `odd_keystone` |
| ACTIVE | 12 | Sun Stone | `ITEM_SUN_STONE` | 3x3 | 15 | 106 `sun_stone` | 107 `sun_stone` |
| ACTIVE | 13 | Star Piece | `ITEM_STAR_PIECE` | 3x3 | 10 | 104 `star_piece` | 105 `star_piece` |
| ACTIVE | 14 | Moon Stone | `ITEM_MOON_STONE` | 4x2 | 8 | 66 `moon_stone` | 67 `moon_stone` |
| ACTIVE | 15 | Moon Stone 90 | `ITEM_MOON_STONE` | 2x4 | 7 | 68 `moon_stone_90deg` | 67 `moon_stone` |
| ACTIVE | 16 | Hard Stone | `ITEM_HARD_STONE` | 2x2 | 20 | 18 `hard_stone` | 19 `hard_stone` |
| ACTIVE | 17 | Thunder Stone | `ITEM_THUNDER_STONE` | 3x3 | 30 | 45 `thunderstone` | 46 `thunderstone` |
| ACTIVE | 18 | Everstone | `ITEM_EVERSTONE` | 4x2 | 20 | 50 `everstone` | 51 `everstone` |
| ACTIVE | 19 | Fire Stone | `ITEM_FIRE_STONE` | 3x3 | 30 | 24 `fire_stone` | 25 `fire_stone` |
| ACTIVE | 20 | Water Stone | `ITEM_WATER_STONE` | 3x3 | 30 | 64 `water_stone` | 65 `water_stone` |
| ACTIVE | 21 | Leaf Stone | `ITEM_LEAF_STONE` | 3x4 | 15 | 96 `leaf_stone` | 97 `leaf_stone` |
| ACTIVE | 22 | Leaf Stone 90 | `ITEM_LEAF_STONE` | 4x3 | 15 | 98 `leaf_stone_90deg` | 97 `leaf_stone` |
| ACTIVE | 23 | Helix Fossil | `ITEM_HELIX_FOSSIL` | 4x4 | 3 | 41 `helix_fossil` | 49 `fossil` |
| ACTIVE | 24 | Helix Fossil 90 | `ITEM_HELIX_FOSSIL` | 4x4 | 3 | 44 `helix_fossil_90deg` | 49 `fossil` |
| ACTIVE | 25 | Helix Fossil 180 | `ITEM_HELIX_FOSSIL` | 4x4 | 3 | 42 `helix_fossil_180deg` | 49 `fossil` |
| ACTIVE | 26 | Helix Fossil 270 | `ITEM_HELIX_FOSSIL` | 4x4 | 3 | 43 `helix_fossil_270deg` | 49 `fossil` |
| ACTIVE | 27 | Dome Fossil | `ITEM_DOME_FOSSIL` | 5x4 | 13 | 58 `dome_fossil` | 49 `fossil` |
| ACTIVE | 28 | Claw Fossil | `ITEM_CLAW_FOSSIL` | 4x5 | 3 | 109 `claw_fossil` | 49 `fossil` |
| ACTIVE | 29 | Claw Fossil 90 | `ITEM_CLAW_FOSSIL` | 5x4 | 3 | 112 `claw_fossil_90deg` | 49 `fossil` |
| ACTIVE | 30 | Claw Fossil 180 | `ITEM_CLAW_FOSSIL` | 4x5 | 3 | 110 `claw_fossil_180deg` | 49 `fossil` |
| ACTIVE | 31 | Claw Fossil 270 | `ITEM_CLAW_FOSSIL` | 5x4 | 3 | 111 `claw_fossil_270deg` | 49 `fossil` |
| ACTIVE | 32 | Root Fossil | `ITEM_ROOT_FOSSIL` | 5x5 | 3 | 69 `root_fossil` | 49 `fossil` |
| ACTIVE | 33 | Root Fossil 90 | `ITEM_ROOT_FOSSIL` | 5x5 | 3 | 72 `root_fossil_90deg` | 49 `fossil` |
| ACTIVE | 34 | Root Fossil 180 | `ITEM_ROOT_FOSSIL` | 5x5 | 3 | 70 `root_fossil_180deg` | 49 `fossil` |
| ACTIVE | 35 | Root Fossil 270 | `ITEM_ROOT_FOSSIL` | 5x5 | 3 | 71 `root_fossil_270deg` | 49 `fossil` |
| ACTIVE | 36 | Old Amber | `ITEM_OLD_AMBER` | 4x4 | 2 | 52 `old_amber` | 53 `old_amber` |
| ACTIVE | 37 | Old Amber 90 | `ITEM_OLD_AMBER` | 4x4 | 3 | 54 `old_amber_90deg` | 53 `old_amber` |
| ACTIVE | 38 | Rare Bone | `ITEM_RARE_BONE` | 3x6 | 5 | 10 `rare_bone` | 11 `rare_bone` |
| ACTIVE | 39 | Rare Bone 90 | `ITEM_RARE_BONE` | 6x3 | 5 | 12 `rare_bone_90deg` | 11 `rare_bone` |
| ACTIVE | 40 | Revive | `ITEM_REVIVE` | 3x3 | 10 | 17 `revive` | 15 `revive` |
| ACTIVE | 41 | Max Revive | `ITEM_MAX_REVIVE` | 3x3 | 2 | 16 `max_revive` | 15 `revive` |
| ACTIVE | 42 | Red Shard | `ITEM_RED_SHARD` | 3x3 | 17 | 88 `red_shard` | 79 `flame_plate` |
| ACTIVE | 43 | Blue Shard | `ITEM_BLUE_SHARD` | 3x3 | 17 | 75 `blue_shard` | 93 `splash_plate` |
| ACTIVE | 44 | Yellow Shard | `ITEM_YELLOW_SHARD` | 4x3 | 17 | 95 `yellow_shard` | 92 `zap_plate` |
| ACTIVE | 45 | Green Shard | `ITEM_GREEN_SHARD` | 4x3 | 17 | 81 `green_shard` | 89 `meadow_plate` |
| ACTIVE | 46 | Heart Scale | `ITEM_HEART_SCALE` | 2x2 L | 33 | 20 `heart_scale` | 21 `heart_scale` |
| ACTIVE | 47 | Armor Fossil | `ITEM_ARMOR_FOSSIL` | 5x4 | 25 | 108 `armor_fossil` | 49 `fossil` |
| ACTIVE | 48 | Skull Fossil | `ITEM_SKULL_FOSSIL` | 4x4 | 25 | 115 `skull_fossil` | 49 `fossil` |
| ACTIVE | 49 | Light Clay | `ITEM_LIGHT_CLAY` | 4x4 | 5 | 73 `light_clay` | 74 `light_clay` |
| ACTIVE | 50 | Iron Ball | `ITEM_IRON_BALL` | 3x3 | 5 | 6 `iron_ball` | 7 `iron_ball` |
| ACTIVE | 51 | Icy Rock | `ITEM_ICY_ROCK` | 4x4 | 11 | 13 `icy_rock` | 14 `icy_rock` |
| ACTIVE | 52 | Smooth Rock | `ITEM_SMOOTH_ROCK` | 4x4 | 11 | 99 `smooth_rock` | 100 `smooth_rock` |
| ACTIVE | 53 | Heat Rock | `ITEM_HEAT_ROCK` | 4x3 | 11 | 22 `heat_rock` | 23 `heat_rock` |
| ACTIVE | 54 | Damp Rock | `ITEM_DAMP_ROCK` | 3x3 | 11 | 113 `damp_rock` | 114 `damp_rock` |
| ACTIVE | 55 | Flame Plate | `ITEM_FLAME_PLATE` | 4x3 | 1 | 86 `plate` | 79 `flame_plate` |
| ACTIVE | 56 | Splash Plate | `ITEM_SPLASH_PLATE` | 4x3 | 1 | 86 `plate` | 93 `splash_plate` |
| ACTIVE | 57 | Zap Plate | `ITEM_ZAP_PLATE` | 4x3 | 1 | 86 `plate` | 92 `zap_plate` |
| ACTIVE | 58 | Meadow Plate | `ITEM_MEADOW_PLATE` | 4x3 | 1 | 86 `plate` | 89 `meadow_plate` |
| ACTIVE | 59 | Icicle Plate | `ITEM_ICICLE_PLATE` | 4x3 | 1 | 86 `plate` | 84 `icicle_plate` |
| ACTIVE | 60 | Fist Plate | `ITEM_FIST_PLATE` | 4x3 | 1 | 86 `plate` | 80 `fist_plate` |
| ACTIVE | 61 | Toxic Plate | `ITEM_TOXIC_PLATE` | 4x3 | 1 | 86 `plate` | 87 `toxic_plate` |
| ACTIVE | 62 | Earth Plate | `ITEM_EARTH_PLATE` | 4x3 | 1 | 86 `plate` | 83 `earth_plate` |
| ACTIVE | 63 | Sky Plate | `ITEM_SKY_PLATE` | 4x3 | 1 | 86 `plate` | 91 `sky_plate` |
| ACTIVE | 64 | Mind Plate | `ITEM_MIND_PLATE` | 4x3 | 1 | 86 `plate` | 94 `mind_plate` |
| ACTIVE | 65 | Insect Plate | `ITEM_INSECT_PLATE` | 4x3 | 1 | 86 `plate` | 76 `insect_plate` |
| ACTIVE | 66 | Stone Plate | `ITEM_STONE_PLATE` | 4x3 | 1 | 86 `plate` | 90 `stone_plate` |
| ACTIVE | 67 | Spooky Plate | `ITEM_SPOOKY_PLATE` | 4x3 | 1 | 86 `plate` | 82 `spooky_plate` |
| ACTIVE | 68 | Draco Plate | `ITEM_DRACO_PLATE` | 4x3 | 1 | 86 `plate` | 78 `draco_plate` |
| ACTIVE | 69 | Dread Plate | `ITEM_DREAD_PLATE` | 4x3 | 1 | 86 `plate` | 77 `dread_plate` |
| ACTIVE | 70 | Iron Plate | `ITEM_IRON_PLATE` | 4x3 | 1 | 86 `plate` | 85 `iron_plate` |

## Shape Manuali

Le righe con rettangolo pieno usano `shape = NULL`.

Le shape manuali sono definite in `src/field/digging.c` per:

- Heart Scale;
- Moon Stone 90;
- Leaf Stone e Leaf Stone 90;
- Helix Fossil;
- Thunder Stone;
- Old Amber;
- Dome Fossil;
- Claw Fossil e rotazioni;
- Root Fossil e rotazioni;
- Rare Bone e Rare Bone 90;
- shard non rettangolari;
- Star Piece / Revive;
- Light Clay;
- Icy Rock;
- Smooth Rock;
- Heat Rock;
- Damp Rock.

## Custom

La tabella base non richiede oggetti custom.

Per aggiungerne uno:

1. Inserire PNG in `data/graphics/digging/parts` o NCGR/NCLR in
   `rawdata/digging/parts`.
2. Aggiungere una riga in `sDigCustomTreasureDefs[]`.
3. Usare `DIG_CUSTOM_OBJECT(slot)`, `DIG_CUSTOM_GFX_NCGR(slot)` e
   `DIG_CUSTOM_GFX_NCLR(slot)`.
4. Impostare width/height e shape occupata.
5. Impostare item reward e peso.
