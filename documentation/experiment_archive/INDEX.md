# Archivio documentazione degli esperimenti

Questa cartella conserva le informazioni contenute nei Markdown delle copie
sperimentali, prima della loro eventuale rimozione. Sono documenti storici:
quando descrivono funzionalita implementate, testate o configurazioni attive,
si riferiscono alla copia sperimentale, non necessariamente a questa copia
CLEAN. Non costituiscono una verifica del codice o della build attuali.

## Fonti

- `rework/experiments/hg-engine/`: tutti i Markdown presenti direttamente nella
  root dell'esperimento sono conservati qui con il nome originale, inclusi
  `CLAUDE.md`, `CONFIG.md`, `CONTRIBUTING.md`, `CREDITS.md` e `README.md`.
  Il Markdown di licenza nella dipendenza `.venv` non riguarda l'esperimento.
- `rework/CLEAN/pre-merge/documentation/overworld_wild_pokemon_experiment.md`:
  diario dell'esperimento sui Pokemon selvatici visibili.

## Contenuti principali

- [Tipo Shadow](shadow_type.md): tipo, interfaccia, asset, layout overlay 129,
  correzione EXP e test dichiarati nella copia sperimentale.
- [Underground Digging](digging.md) e [tesori](digging_treasures.md):
  funzionamento dichiarato, integrazione script, asset, premi e tabelle.
- [Pokemon selvatici visibili](overworld_wild_pokemon_experiment.md): diario
  dettagliato, risultati di test, problemi risolti e passi ancora aperti.
- [Note operative sperimentali](CLAUDE.md): riepilogo storico dei primi due
  esperimenti e dell'ambiente utilizzato; non e una direttiva per CLEAN.

L'archiviazione conserva solo documentazione: non trasferisce codice, asset o
configurazioni e non prova che le funzionalita siano presenti nella copia CLEAN.
Prima di integrare un esperimento, confrontare la documentazione con lo stato
attuale e verificare build e comportamento in gioco.
