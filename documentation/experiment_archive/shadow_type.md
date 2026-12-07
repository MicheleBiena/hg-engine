# Shadow Type

Esperimento concluso: il tipo Shadow e' integrato come nuovo tipo reale in
HGSS/hg-engine, senza sostituire Mystery/Fairy. Questo documento conserva solo
lo stato finale e le informazioni utili per manutenzione, rebuild e asset.

## Stato Finale

- `TYPE_SHADOW` usa l'id HGSS `20`.
- `NUMBER_OF_MON_TYPES` e' `21`.
- `TYPE_MAX` punta a `TYPE_SHADOW`.
- Il nome `Shadow` e' in `data/text/735.txt`.
- La type chart e' neutrale finche' non vengono aggiunte righe dedicate.
- `typeToBerryMapping[TYPE_SHADOW] = ITEM_NONE`, quindi le bacche
  riduci-danno non si attivano per Shadow.
- Sinfae puo' usare `types TYPE_PSYCHIC, TYPE_SHADOW`.
- Le mosse possono usare `type TYPE_SHADOW`.

## File Principali

- `include/battle.h`: id tipo, `TYPE_MAX`, `NUMBER_OF_MON_TYPES`,
  `TYPE_SHADOW_INTERNAL`, extern della berry table.
- `armips/include/constants.s`: stessi id lato armips.
- `include/config.h` e `armips/include/config.s`: toggle
  `SHADOW_TYPE_IMPLEMENTED`.
- `data/text/735.txt`: stringa `Shadow`.
- `src/battle/other_battle_calculators.c`: mapping type HGSS/internal,
  sanitizzazione tipi, berry table.
- `src/battle/battle_script_commands.c`: `addtype` accetta fino a `TYPE_MAX`.
- `armips/global.s`: include `armips/asm/shadow_type.s`.
- `armips/asm/shadow_type.s`: patch grafiche finali per badge e fight menu.
- `rawdata/battle_gfx/8_369_shadow`: badge Shadow battle/party.
- `rawdata/battle_gfx/8_074`: palette badge battle/party.
- `rawdata/dex_gfx/8_124`: badge Shadow dex/Pokedex.
- `rawdata/dex_gfx/8_035`: palette badge dex/Pokedex.

## NARC E Asset

Battle, party e Trainer Memo:

- NARC: `a/0/0/8` (`battlegfx.narc`);
- Shadow gfx: file `369` / `0x171`;
- Shadow palette: palette `2` in file `74` / `8_074`;
- sorgente PNG: `rawdata/battle_gfx_sources/shadow.png`;
- formato badge: `32x16`, 4bpp/tile-based, palette esterna.

Dex/Pokedex:

- NARC: `a/0/6/8` (`dexgfx.narc`);
- Dark reference: file `48` / `0x30`;
- Fairy reference: file `123` / `0x7B`;
- Shadow gfx: file `124` / `0x7C`;
- Shadow palette: palette `3` in file `35` / `8_035`;
- formato badge: `48x16`, 4bpp/tile-based, palette esterna;
- ordine tile Shadow: chunk `32x16` piu' chunk `16x16`, quindi `4x2` tile
  a sinistra e `2x2` tile a destra.

Nota importante: il file Shadow dex deve chiamarsi esattamente `8_124`.
`a/0/6/8` contiene gia' lo slot 124, quindi un nome tipo `8_124_shadow`
viene aggiunto come file extra invece di sostituire quello letto dal gioco.

Sorgenti PNG editabili in `rawdata/dex_gfx_sources/`:

- `fairy.png`: export del badge Fairy dex;
- `dark_reference.png`: export del badge Dark vanilla dex;
- `shadow.png`: sorgente Shadow attivo;
- `shadow_edit_base.png`: copia editabile di Shadow da usare come base.
- `Shadow type big.png`: sorgente RGBA fornito dall'utente prima del remap
  sugli indici palette finali.

Nota visualizzazione: questi asset sono NCGR tile-based, non bitmap lineari.
Se aperti con dimensioni arbitrarie in un editor NARC appaiono "jumbled up".
Usare `48x16` per i PNG sorgenti dex e `32x16` per battle, con tile 8x8 e
palette separata. Il binario dex `8_124` e' preordinato in chunk `4x2 + 2x2`
per il Pokedex, quindi puo' sembrare scomposto se visto come bitmap lineare.

## Badge Battle/Party

Shadow non usa una quarta palette battle. Il Trainer Memo usa gia' lo slot OBJ
successivo alle tre palette type vanilla, quindi una palette `3`
aggiunta a `a/0/0/8` produceva rettangoli neri.

Soluzione finale:

- loader ARM9 lasciato a 3 palette;
- `TYPE_SHADOW_BATTLE_ICON_PAL = 2`;
- Shadow e' impacchettato nella palette condivisa `2`;
- i colori comuni/grigi/bianco riusano slot esistenti;
- lo slot libero `13` contiene il blu scuro Shadow.

## Badge Dex/Pokedex

Il percorso dex/Pokedex non usa il file battle `369`: carica da `a/0/6/8`.
Per questo Shadow ha un asset separato:

- `TYPE_SHADOW_DEX_ICON_GFX = 0x7C`;
- `TYPE_SHADOW_DEX_ICON_PAL = 0x03`;
- `rawdata/dex_gfx/8_124`;
- `rawdata/dex_gfx/8_035`.

Le tabelle estese dex/Pokedex stanno in overlay `0129` a offset `0x600`, prima
del payload C linkato.

## Fight Menu

La move selection non usa le palette dei badge. Overlay `0006` contiene una
tabella di puntatori a palette da 16 colori, una per tipo. La tabella vanilla
aveva solo 18 entry; `TYPE_SHADOW = 20` leggeva fuori tabella e rendeva il
pulsante nero/corrotto.

Soluzione finale in `armips/asm/shadow_type.s`:

- helper vanilla a `overlay_0006 + 0x0` lasciato intatto;
- literal tabella a `0x14` puntato alla tabella espansa `0x0221BDC4`;
- literal fallback `-1` a `0x18` puntato a Normal (`0x0221BB4C`);
- vecchio blocco fallback a `0x0221BB6C` riusato come palette Shadow;
- entry `TYPE_SHADOW` della tabella espansa puntata a `0x0221BB6C`.

Palette Shadow move-button:

```text
0: 0x75CD  1: 0x7FFF  2: 0x7F7B  3: 0x7E97
4: 0x714E  5: 0x590B  6: 0x44C8  7: 0x3085
8: 0x2043  9: 0x7EDC 10: 0x18C6 11: 0x0000
12:0x318C 13: 0x52F9 14: 0x637C 15: 0x0000
```

Dump atteso dopo una build reale:

```text
0014: 0221BDC4
0018: 0221BB4C
016C: 75CD 7FFF 7F7B 7E97 714E 590B 44C8 3085
017C: 2043 7EDC 18C6 0000 318C 52F9 637C 0000
0414: 0221BB6C
0418: 00000000
041C: 00000000
```

Nota: `tools/armips` da PowerShell puo' tornare exit code `0` senza patchare
davvero. Verificare questi dump solo nell'ambiente build che esegue armips
correttamente.

## Overlay 129

La collisione che causava freeze field era dovuta alle tabelle dex/Pokedex
piazzate dentro il payload C di overlay `0129`.

Layout finale:

- `overlay_0129 + 0x600`: tabelle armips Shadow per il dex/Pokedex;
- `overlay_0129 + 0x700`: inizio payload C hg-engine.

Valori da tenere allineati:

- `armips/asm/shadow_type.s`: `SUMMARY_TYPE_ICON_TABLE_OFFSET equ 0x600`;
- `scripts/make.py`: `OFFSET_START_IN_129 = 0x700`;
- `src/linker.ld`: ORIGIN/LENGTH da `0x023D8000 + 0x700`.

Quando si cambia questo punto serve:

```sh
make clean_code
make -j12
```

## EXP E sqrt

Il bug `37038 Exp. Points` non era causato dal tipo Shadow in se'. La formula
EXP moderna usa `sqrt()` in `src/save.c`; la funzione deve leggere i registri
hardware sqrt come `volatile`, azzerare la parte alta del parametro, impostare
la modalita' 32-bit, aspettare il busy bit e solo poi leggere il risultato.

Non rimuovere quel polling e non sostituire le letture MMIO con macro non
volatile.

## Aggiungere Efficacia Shadow

Per rendere Shadow non neutrale:

1. Aggiungere le righe desiderate a `TypeEffectivenessTable` in
   `src/battle/battle_pokemon.c`.
2. Aggiornare `TYPE_EFFECTIVENESS_ENTRIES` in `include/battle.h` del numero di
   righe aggiunte.
3. Verificare danno, messaggi di efficacia e AI type calc.

## Test Confermati

- Sinfae Psico/Shadow mostra correttamente i badge.
- Mossa Shadow visibile e selezionabile in fight menu.
- Badge Shadow visibile anche nel Pokedex.
- Sezione professore/Pokedex non freeza dopo il fix overlay `0129`.
- EXP post-battle tornata normale dopo il fix `sqrt()`.
