# Underground Digging Minigame

Guida stabile per portare e mantenere il minigioco di scavo stile Sinnoh
Underground in hg-engine/HGSS.

## Stato

Il minigioco e' funzionante:

- avvio da script con `start_digging` / `StartDigging`;
- fade puliti in entrata e uscita;
- backup/restore del display e della SUB OBJ VRAM/OAM;
- testo sullo schermo superiore;
- griglia touch sullo schermo inferiore;
- martello e piccozza con animazioni Platinum-like;
- dirt layer progressivi;
- rocce dure come ostacoli;
- 2-4 tesori casuali;
- vittoria quando tutti i tesori sono scoperti;
- crollo quando la salute del muro arriva a 0;
- reward nella Bag HGSS;
- shimmer palette al ritrovamento;
- screen shake e tendina nera sul crollo;
- suoni di colpo, ritrovamento e crollo;
- BGM abbassato durante il minigioco e ripristinato al ritorno allo script.

## File

- `include/config.h`: abilita `IMPLEMENT_UNDERGROUND_DIG` e definisce
  `FLAG_UNDERGROUND_DIG_TRIGGER`.
- `armips/include/config.s`: abilita la parte armips dello stesso flag.
- `armips/include/flags.s`: espone `FLAG_UNDERGROUND_DIG_TRIGGER`.
- `armips/include/scriptmacros.s`: definisce `start_digging` e `StartDigging`.
- `src/script_new_cmds.c`: collega il comando script custom al task C.
- `src/digging.c`: ponte verso l'entry point overlay.
- `asm/field/digging_entry.s`: entry point armips dell'overlay.
- `src/field/digging.c`: implementazione completa del minigioco.
- `narcs.mk` / `Makefile`: ricostruzione append-only del NARC parti custom.
- `scripts/build_digging_parts.py`: conversione/copia asset custom.
- `digging_treasures.md`: tabella dei tesori attivi, blacklist e indici
  grafici.

## Avvio Da Script

Usare sempre la macro, non il comando custom grezzo:

```asm
start_digging
```

oppure, nello stile macro alternativo:

```asm
StartDigging
```

Le macro fanno tre cose:

1. Abbassano il BGM con `fade_out_bgm` / `FadeOutMusic`.
2. Avviano `NEW_COMMAND_UNDERGROUND_TRIGGER`.
3. Ripristinano il BGM con `fade_in_bgm` / `FadeInMusic` quando il task torna
   allo script.

I valori sono in `armips/include/scriptmacros.s`:

```asm
.equ DIGGING_BGM_VOLUME, 48
.equ DIGGING_BGM_FADE_FRAMES, 16
```

## Flusso Runtime

`start_digging` passa da `Script_RunNewCmd()`, che chiama
`digging_start_task()`. Il wrapper entra nell'overlay e chiama
`digging_overlay_start_task()`, che usa `TaskManager_Call()` per sospendere il
caller finche' il minigioco non termina.

La scena ha questi stati:

- fade out field;
- init del minigioco sotto nero;
- due frame di settle;
- fade in game;
- play;
- fade out game;
- restore field;
- fade in field.

Durante l'init il codice salva registri display, palette, tilemap, SUB OBJ
VRAM/OAM e i layer usati. Durante il restore rimette tutto e azzera gli offset
di shake.

## Layer Video

Schermo superiore/main:

- BG3 dedicato al testo del minigioco.

Schermo inferiore/sub:

- BG0: interfaccia base da `a/0/5/0`;
- BG1: oggetti, rocce dure, tesori e underlay parete pulita;
- BG2: dirt/copristrato;
- OBJ sub: crack end, tool effect e hit effect.

Gli OBJ non vengono disegnati nello stesso frame del touch: il touch arma i
timer, poi il task aggiorna e flusha OAM nel frame successivo. Questo evita il
flash del menu inferiore.

## Asset NARC

`DIG_NARC_INTERFACE = 50` (`a/0/5/0`):

- `0`: NCGR interfaccia;
- `1`: NCLR interfaccia;
- `2`: NSCR interfaccia.

`DIG_NARC_PARTS = 53` (`a/0/5/3`):

- `8`: palette dirt;
- `9`: tiles dirt;
- `26`: palette parti/rocce;
- `27..40`: rocce dure;
- indici tesori in `digging_treasures.md`;
- `116+`: slot custom append-only.

`DIG_NARC_ANIM = 62` (`a/0/6/2`):

- `0`: palette crack end;
- `1/2/3`: anim/cell/grafica crack end;
- `4/5/6/7`: anim/cell/grafica/palette tool e hit effects.

Offset file Nitro usati:

```c
#define DIG_NCGR_OFFSET 0x30
#define DIG_NCLR_OFFSET 0x28
#define DIG_NSCR_OFFSET 0x24
```

## Rocce Dure

Mapping confermato:

```c
#define DIG_ROCK_H_NCGR     27
#define DIG_ROCK_V_NCGR     28
#define DIG_ROCK_SQUARE_NCGR 29
#define DIG_ROCK_T_NCGR     30
#define DIG_ROCK_T180_NCGR  31
#define DIG_ROCK_T270_NCGR  32
#define DIG_ROCK_T90_NCGR   33
#define DIG_ROCK_Z_NCGR     34
#define DIG_ROCK_Z90_NCGR   35
#define DIG_ROCK_S_NCGR     36
#define DIG_ROCK_S90_NCGR   37
#define DIG_ROCK_LARGE_SQUARE_NCGR 38
#define DIG_ROCK_VERTICAL_RECT_NCGR 39
#define DIG_ROCK_HORIZONTAL_RECT_NCGR 40
```

Le forme attive sono orizzontale, verticale, quadrato 2x2, T, T90, T180, T270,
Z, Z90, S, S90, quadrato 3x3, rettangolo verticale e rettangolo orizzontale.

## Tesori

I tesori sono definiti in `sDigTreasureDefs[]`.

Regole attive:

- le sfere Platinum sono in blacklist HGSS;
- `DIG_OBJECT_ODD_KEYSTONE` e' in `sDigUserObjectBlacklist`;
- il numero di tesori per partita e' casuale tra 2 e 4;
- i pesi sono singoli `u16`, senza Trainer ID o Dex Nazionale;
- ogni peso attivo usa il massimo dei quattro pesi Platinum originali;
- le rotazioni sono righe separate;
- Heart Scale usa la shape a L di Platinum;
- le rocce dure non sono tesori e non contano nel testo superiore.

Per escludere un oggetto senza toccare la tabella base, aggiungere il suo
`DIG_OBJECT_*` a `sDigUserObjectBlacklist`.

## Reward

A fine partita `DigEndGame()` chiama `DigGiveDugTreasureRewards()`.

Ogni tesoro liberato viene risolto da `DigResolveTreasureReward()` in:

- `ITEM_*` hg-engine;
- quantita' premio.

Il reward viene dato con:

```c
Bag_AddItem(Sav2_Bag_get(SaveBlock2_get()), itemId, quantity, HEAPID_WORLD);
```

## Audio

I SE sono definiti in cima a `src/field/digging.c` tramite `DIG_SE_*`.

Mapping attivo:

- crollo: `SEQ_SE_DP_UG_001`;
- colpo piccozza: `SEQ_SE_DP_UG_002`;
- colpo martello: `SEQ_SE_DP_UG_003`;
- colpo su roccia dura: `SEQ_SE_DP_UG_004`;
- tesoro scoperto: `SEQ_SE_DP_KIRAKIRA4`, fallback `SEQ_SE_DP_KIRAKIRA3`.

HGSS contiene questi ID nello SDAT. Gli effetti DP Underground usano
`BANK_SE_DIG`, quindi `DigDisplayInit()` chiama:

```c
GF_Snd_LoadSeqEx(se, NNS_SND_ARC_LOAD_ALL);
```

prima del primo input. I punti gameplay chiamano poi `PlaySE()`.

`PlaySE` e `Snd_SePlay` sono alias dello stesso indirizzo; non serve cambiare
wrapper per il player.

## Oggetti Custom

Le definizioni custom vanno in `sDigCustomTreasureDefs[]`.

Usare:

```c
DIG_CUSTOM_OBJECT(slot)
DIG_CUSTOM_GFX_NCGR(slot)
DIG_CUSTOM_GFX_NCLR(slot)
```

Gli asset si aggiungono senza ricostruire a mano il NARC base:

- PNG in `data/graphics/digging/parts`;
- oppure NCGR/NCLR prebuilt in `rawdata/digging/parts`;
- il primo slot custom parte dall'indice NARC `116`;
- ogni slot occupa una coppia NCGR/NCLR.

Il PNG puo' essere indexed o RGB/RGBA. Il build script converte a 16 colori e
usa il pixel in alto a sinistra come color-key se e' opaco.

## Build E Test

Il progetto viene testato costruendo la ROM e provando in melonDS. In questa
workspace il build finale viene lanciato dall'utente.

Controlli utili prima di consegnare modifiche:

```powershell
git diff --check -- src\field\digging.c src\digging.c src\script_new_cmds.c armips\include\scriptmacros.s digging.md digging_treasures.md
```

## Nota Freeze Check Var 16552

`16552` e' `0x40A8` (`VAR_UNK_40A8` in `armips/include/vars.s`). Non e' una
variabile introdotta dal tipo Shadow ne' dal minigioco di scavo: e' una var
vanilla usata da alcuni script.

Primo sospetto controllato: il comando script `208`, riusato come carrier per
i nuovi comandi (`RunNewCommand` / `DummyTextTrap`). La ricerca grezza nel NARC
script trova byte `D0 00` vicino a script che leggono `0x40A8`, ma almeno uno
di quei casi e' un operando interno di un altro comando, non un opcode `208`
reale.

Problema pratico trovato: molti `208` vanilla usano slot `0`; senza una
guardia, `Script_RunNewCmd()` li interpreta come `QueueNewRepel` e puo'
chiamare `SetScriptVar()` con l'halfword vanilla del dummy command, cioe' con
un valore che non e' la var `0x800C` attesa dal sistema repellenti.

Fix applicato:

- `QueueNewRepel` viene eseguito solo se `slot == 0` e `arg0 == 0x800C`;
- `StartDigging` ora passa una firma esplicita `0xD166`;
- `digging_start_task()` viene chiamato solo se `slot == 3` e
  `arg0 == 0xD166`;
- gli altri `DummyTextTrap` vanilla con opcode `208` vengono consumati e
  ignorati, come dummy command.

Aggiornamento: il freeze del professore prima di `FacePlayer` e' coerente con
una corruzione di overlay `129`, non con `CompareVarValue 16552`. Le tabelle
summary/dex della patch Shadow erano state messe a un offset che cadeva dentro
il payload C linkato. Il fix e' documentato in `shadow_type.md` e riserva
`overlay_0129 + 0x600` alle tabelle armips, spostando il payload C a `0x700`.

## Regole Di Manutenzione

- Usare `start_digging` / `StartDigging`, non `RunNewCommand` diretto.
- Non contare le rocce dure come oggetti sepolti.
- Non invertire i mapping `27/28/39/40`.
- Non reintrodurre debug mode nel codice base.
- Non aggiungere asset custom di prova alla release.
- Non cambiare i punti gameplay per ritoccare il timbro audio: cambiare solo
  le costanti `DIG_SE_*`.
- Non compattare gli indici grafici se il NARC mantiene l'ordine Platinum.
