# Project Notes

Questo file e' il promemoria operativo della workspace. Gli esperimenti sul
tipo Shadow sono conclusi: il percorso stabile e' documentato in
`shadow_type.md`, mentre qui restano solo le regole e gli appunti utili per
continuare a lavorare senza riaprire vecchi test diagnostici.

## Regole Di Lavoro

- Non usare WSL da questa sessione/workspace.
- L'utente lancia `make` e testa in melonDS.
- In questa sessione PowerShell `make` e gli strumenti ARM non sono nel PATH.
- `tools/armips` da PowerShell puo' non applicare le patch perche' e' un ELF:
  fidarsi solo della build nell'ambiente che esegue davvero armips.
- Dopo modifiche a linker, overlay o codice C linkato, usare una rebuild pulita:

```sh
make clean_code
make -j12
```

## Stato Shadow Type

- `TYPE_SHADOW` e' un tipo reale con id `20`.
- `NUMBER_OF_MON_TYPES` e' `21`; `TYPE_MAX` punta a `TYPE_SHADOW`.
- Il tipo e' visibile in battaglia, Trainer Memo e Pokedex.
- Il fight menu usa una palette dedicata per i lati delle mosse Shadow.
- La type chart Shadow e' neutrale finche' non vengono aggiunte righe dedicate.
- I dettagli tecnici, asset e NARC sono in `shadow_type.md`.

Nota importante: il bug dell'EXP enorme era legato a `sqrt()` in `src/save.c`.
La formula EXP moderna usa l'hardware sqrt del DS; i registri MMIO devono
restare `volatile`, con polling del busy bit prima di leggere il risultato.

## Overlay 129

Overlay `0129` ha una piccola area riservata per tabelle armips:

- `0x600-0x6FF`: tabelle armips, inclusa la tabella dex/Pokedex Shadow;
- `0x700+`: payload C linkato da hg-engine.

I punti da tenere allineati sono:

- `armips/asm/shadow_type.s`: `SUMMARY_TYPE_ICON_TABLE_OFFSET equ 0x600`;
- `scripts/make.py`: `OFFSET_START_IN_129 = 0x700`;
- `src/linker.ld`: ORIGIN/LENGTH partono da `0x023D8000 + 0x700`.

Se questi valori si disallineano, si possono creare freeze field o crash che
sembrano scollegati dal tipo Shadow.

## Underground Digging

Il minigioco di scavo stile Sinnoh Underground e' integrato e avviabile da
script con:

```asm
start_digging
```

oppure:

```asm
StartDigging
```

Le macro abbassano la BGM, avviano il task e ripristinano la musica al ritorno.

File principali:

- `include/config.h`: `IMPLEMENT_UNDERGROUND_DIG`,
  `FLAG_UNDERGROUND_DIG_TRIGGER`;
- `armips/include/config.s`: define armips della feature;
- `armips/include/scriptmacros.s`: macro `start_digging` / `StartDigging`;
- `src/script_new_cmds.c`: sub-command custom;
- `src/digging.c`: wrapper verso l'overlay;
- `asm/field/digging_entry.s`: entry point overlay;
- `src/field/digging.c`: gameplay/render/audio;
- `digging.md`: guida tecnica completa;
- `digging_treasures.md`: tesori, blacklist e mapping grafici.

Guardia script: `Script_RunNewCmd()` usa l'argomento `0xD166` per riconoscere
il minigioco. Usare sempre le macro script, non chiamare il comando custom a
mano.

NARC utili:

- `a/0/5/0`: interfaccia;
- `a/0/5/3`: parti, rocce e tesori;
- `a/0/6/2`: animazioni/tool effects.

Per aggiungere oggetti custom, seguire il flusso append-only descritto in
`digging.md` e `digging_treasures.md`.

## Verifica

Controlli rapidi utili prima di consegnare modifiche:

```powershell
git diff --check -- CLAUDE.md shadow_type.md src\save.c armips\asm\shadow_type.s
```

Build e test runtime restano a carico dell'utente nello stesso ambiente usato
per generare la ROM testata in melonDS.
