
# Gestione Spese Personali e Budget (C++ & SQLite)

Progetto universitario sviluppato in C++ con database locale SQLite3 per tenere traccia delle spese quotidiane, suddividerle per categoria, impostare dei limiti di budge mensili e consultare alcuni report di riepilogo da terminale.

## Come è organizzato il progetto

* `src/main.cpp`: sorgente principale dell'applicazione (menu, controlli sugli input e query verso il database).
* `src/sqlite3.c` e `src/sqlite3.h`: libreria SQLite3 (versione *amalgamation*) inclusa direttamente nel progetto per evitare dipendenze esterne.
* `sql/database.sql`: script con la creazione delle tabelle, i vincoli di integrità e qualche dato iniziale di prova.
* `demo/`: cartella con gli screenshot dei test eseguiti sul programma (gestione errori, inserimenti e report).

## Compilazione ed esecuzione (Windows)

Il programma è stato compilato su Windows usando Mingw-w64 (`gcc` e `g++`). Dalla cartella principale del progetto (`PersonalExpenseSystem`):

1. Compilare il sorgente C di SQLite (basta farlo una sola volta):
   ```powershell
   gcc -c src/sqlite3.c -o src/sqlite3.o
   ```
