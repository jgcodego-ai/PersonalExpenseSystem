PRAGMA foreign_keys = ON;

CREATE TABLE IF NOT EXISTS categorie (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    nome TEXT NOT NULL UNIQUE CHECK (LENGTH(TRIM(nome)) > 0)
);


CREATE TABLE IF NOT EXISTS spese (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    data TEXT NOT NULL CHECK (data LIKE '____-__-__'),
    importo REAL NOT NULL CHECK (importo > 0),
    descrizione TEXT,
    categoria_id INTEGER NOT NULL,
    FOREIGN KEY (categoria_id) REFERENCES categorie(id)
);


CREATE TABLE IF NOT EXISTS budget (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    mese TEXT NOT NULL CHECK (mese LIKE '____-__'),
    importo REAL NOT NULL CHECK (importo > 0),
    categoria_id INTEGER NOT NULL,
    UNIQUE (mese, categoria_id),
    FOREIGN KEY (categoria_id) REFERENCES categorie(id)
);


INSERT INTO categorie (nome) VALUES
    ('Alimentari'),
    ('Trasporti'),
    ('Bollette');

INSERT INTO spese (data, importo, descrizione, categoria_id) VALUES
    ('2025-01-15', 25.00, 'Pranzo', 1),
    ('2025-01-18', 295.50, 'Spesa settimanale supermercato', 1),
    ('2025-01-10', 120.00, 'Abbonamento mensile trasporti', 2),
    ('2025-01-20', 85.00, NULL, 3);

INSERT INTO budget (mese, importo, categoria_id) VALUES
    ('2025-01', 300.00, 1),
    ('2025-01', 150.00, 2),
    ('2025-01', 100.00, 3);