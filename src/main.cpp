#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <limits>
#include <iomanip>
#include "sqlite3.h"

std::string pulisciSpazi(const std::string& testo) {
    size_t inizio = testo.find_first_not_of(" \t\r\n");
    if (inizio == std::string::npos) {
        return "";
    }
    size_t fine = testo.find_last_not_of(" \t\r\n");
    return testo.substr(inizio, fine - inizio + 1);
}

bool formatoDataValido(const std::string& data) {
    if (data.size() != 10 || data[4] != '-' || data[7] != '-') {
        return false;
    }
    for (int i = 0; i < 10; ++i) {
        if (i == 4 || i == 7) continue;
        if (data[i] < '0' || data[i] > '9') {
            return false;
        }
    }
    return true;
}

bool formatoMeseValido(const std::string& mese) {
    if (mese.size() != 7 || mese[4] != '-') {
        return false;
    }
    for (int i = 0; i < 7; ++i) {
        if (i == 4) continue;
        if (mese[i] < '0' || mese[i] > '9') {
            return false;
        }
    }
    return true;
}

bool tabellaEsiste(sqlite3* db, const std::string& nomeTabella) {
    sqlite3_stmt* stmt = nullptr;
    std::string query = "SELECT name FROM sqlite_master WHERE type='table' AND name=?;";

    if (sqlite3_prepare_v2(db, query.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        return false;
    }

    sqlite3_bind_text(stmt, 1, nomeTabella.c_str(), -1, SQLITE_STATIC);
    bool trovata = (sqlite3_step(stmt) == SQLITE_ROW);
    sqlite3_finalize(stmt);
    return trovata;
}

bool inizializzaDatabase(sqlite3* db, const std::string& percorsoSql) {
    sqlite3_exec(db, "PRAGMA foreign_keys = ON;", nullptr, nullptr, nullptr);

    if (tabellaEsiste(db, "categorie")) {
        return true;
    }

    std::ifstream fileSql(percorsoSql);
    if (!fileSql.is_open()) {
        std::cerr << "Errore: impossibile aprire il file " << percorsoSql << std::endl;
        return false;
    }

    std::stringstream buffer;
    buffer << fileSql.rdbuf();
    std::string scriptSql = buffer.str();

    char* errMsg = nullptr;
    if (sqlite3_exec(db, scriptSql.c_str(), nullptr, nullptr, &errMsg) != SQLITE_OK) {
        std::cerr << "Errore esecuzione SQL: " << errMsg << std::endl;
        sqlite3_free(errMsg);
        return false;
    }

    std::cout << "Database inizializzato con successo da " << percorsoSql << "!" << std::endl;
    return true;
}

void moduloGestioneCategorie(sqlite3* db) {
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

    std::string nomeCategoria;
    std::cout << "\n--- GESTIONE CATEGORIE ---" << std::endl;
    std::cout << "Inserisci il nome della nuova categoria: ";
    std::getline(std::cin, nomeCategoria);

    nomeCategoria = pulisciSpazi(nomeCategoria);

    if (nomeCategoria.empty()) {
        std::cout << "Errore: il nome della categoria non puo' essere vuoto." << std::endl;
        return;
    }

    sqlite3_stmt* stmtCheck = nullptr;
    std::string queryCheck = "SELECT id FROM categorie WHERE LOWER(nome) = LOWER(?);";

    if (sqlite3_prepare_v2(db, queryCheck.c_str(), -1, &stmtCheck, nullptr) != SQLITE_OK) {
        std::cerr << "Errore preparazione SELECT: " << sqlite3_errmsg(db) << std::endl;
        return;
    }

    sqlite3_bind_text(stmtCheck, 1, nomeCategoria.c_str(), -1, SQLITE_STATIC);
    bool esisteGia = (sqlite3_step(stmtCheck) == SQLITE_ROW);
    sqlite3_finalize(stmtCheck);

    if (esisteGia) {
        std::cout << "La categoria esiste gia'." << std::endl;
        return;
    }

    sqlite3_stmt* stmtInsert = nullptr;
    std::string queryInsert = "INSERT INTO categorie (nome) VALUES (?);";

    if (sqlite3_prepare_v2(db, queryInsert.c_str(), -1, &stmtInsert, nullptr) != SQLITE_OK) {
        std::cerr << "Errore preparazione INSERT: " << sqlite3_errmsg(db) << std::endl;
        return;
    }

    sqlite3_bind_text(stmtInsert, 1, nomeCategoria.c_str(), -1, SQLITE_STATIC);

    if (sqlite3_step(stmtInsert) == SQLITE_DONE) {
        std::cout << "Categoria inserita correttamente." << std::endl;
    } else {
        std::cerr << "Errore inserimento categoria: " << sqlite3_errmsg(db) << std::endl;
    }

    sqlite3_finalize(stmtInsert);
}

void moduloInserisciSpesa(sqlite3* db) {
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

    std::string data;
    double importo = 0.0;
    std::string nomeCategoria;
    std::string descrizione;

    std::cout << "\n--- INSERISCI SPESA ---" << std::endl;

    std::cout << "Data (formato YYYY-MM-DD): ";
    std::getline(std::cin, data);
    data = pulisciSpazi(data);

    std::cout << "Importo: ";
    std::cin >> importo;
    if (std::cin.fail()) {
        std::cin.clear();
        importo = -1.0;
    }
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

    std::cout << "Nome della categoria: ";
    std::getline(std::cin, nomeCategoria);
    nomeCategoria = pulisciSpazi(nomeCategoria);

    std::cout << "Descrizione (facoltativa, premi Invio per saltare): ";
    std::getline(std::cin, descrizione);
    descrizione = pulisciSpazi(descrizione);

    if (importo <= 0.0) {
        std::cout << "Errore: l'importo deve essere maggiore di zero." << std::endl;
        return;
    }

    if (!formatoDataValido(data)) {
        std::cout << "Errore: la data deve rispettare il formato YYYY-MM-DD (es. 2025-01-25)." << std::endl;
        return;
    }

    sqlite3_stmt* stmtCat = nullptr;
    std::string queryCat = "SELECT id FROM categorie WHERE LOWER(nome) = LOWER(?);";

    if (sqlite3_prepare_v2(db, queryCat.c_str(), -1, &stmtCat, nullptr) != SQLITE_OK) {
        std::cerr << "Errore preparazione SELECT categoria: " << sqlite3_errmsg(db) << std::endl;
        return;
    }

    sqlite3_bind_text(stmtCat, 1, nomeCategoria.c_str(), -1, SQLITE_STATIC);

    int categoriaId = -1;
    if (sqlite3_step(stmtCat) == SQLITE_ROW) {
        categoriaId = sqlite3_column_int(stmtCat, 0);
    }
    sqlite3_finalize(stmtCat);

    if (categoriaId == -1) {
        std::cout << "Errore: la categoria non esiste." << std::endl;
        return;
    }

    sqlite3_stmt* stmtIns = nullptr;
    std::string queryIns = "INSERT INTO spese (data, importo, descrizione, categoria_id) VALUES (?, ?, ?, ?);";

    if (sqlite3_prepare_v2(db, queryIns.c_str(), -1, &stmtIns, nullptr) != SQLITE_OK) {
        std::cerr << "Errore preparazione INSERT spesa: " << sqlite3_errmsg(db) << std::endl;
        return;
    }

    sqlite3_bind_text(stmtIns, 1, data.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_double(stmtIns, 2, importo);

    if (descrizione.empty()) {
        sqlite3_bind_null(stmtIns, 3);
    } else {
        sqlite3_bind_text(stmtIns, 3, descrizione.c_str(), -1, SQLITE_STATIC);
    }

    sqlite3_bind_int(stmtIns, 4, categoriaId);

    if (sqlite3_step(stmtIns) == SQLITE_DONE) {
        std::cout << "Spesa inserita correttamente." << std::endl;
    } else {
        std::cerr << "Errore inserimento spesa: " << sqlite3_errmsg(db) << std::endl;
    }

    sqlite3_finalize(stmtIns);
}

void moduloDefinisciBudget(sqlite3* db) {
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

    std::string mese;
    std::string nomeCategoria;
    double importoBudget = 0.0;

    std::cout << "\n--- DEFINISCI BUDGET MENSILE ---" << std::endl;

    std::cout << "Mese (formato YYYY-MM): ";
    std::getline(std::cin, mese);
    mese = pulisciSpazi(mese);

    std::cout << "Nome della categoria: ";
    std::getline(std::cin, nomeCategoria);
    nomeCategoria = pulisciSpazi(nomeCategoria);

    std::cout << "Importo del budget: ";
    std::cin >> importoBudget;
    if (std::cin.fail()) {
        std::cin.clear();
        importoBudget = -1.0;
    }
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

    if (importoBudget <= 0.0) {
        std::cout << "Errore: il budget deve essere maggiore di zero." << std::endl;
        return;
    }

    if (!formatoMeseValido(mese)) {
        std::cout << "Errore: il mese deve rispettare il formato YYYY-MM (es. 2025-01)." << std::endl;
        return;
    }

    sqlite3_stmt* stmtCat = nullptr;
    std::string queryCat = "SELECT id FROM categorie WHERE LOWER(nome) = LOWER(?);";

    if (sqlite3_prepare_v2(db, queryCat.c_str(), -1, &stmtCat, nullptr) != SQLITE_OK) {
        std::cerr << "Errore preparazione SELECT categoria: " << sqlite3_errmsg(db) << std::endl;
        return;
    }

    sqlite3_bind_text(stmtCat, 1, nomeCategoria.c_str(), -1, SQLITE_STATIC);

    int categoriaId = -1;
    if (sqlite3_step(stmtCat) == SQLITE_ROW) {
        categoriaId = sqlite3_column_int(stmtCat, 0);
    }
    sqlite3_finalize(stmtCat);

    if (categoriaId == -1) {
        std::cout << "Errore: la categoria non esiste." << std::endl;
        return;
    }

    sqlite3_stmt* stmtUpsert = nullptr;
    std::string queryUpsert =
        "INSERT INTO budget (mese, importo, categoria_id) VALUES (?, ?, ?) "
        "ON CONFLICT(mese, categoria_id) DO UPDATE SET importo = excluded.importo;";

    if (sqlite3_prepare_v2(db, queryUpsert.c_str(), -1, &stmtUpsert, nullptr) != SQLITE_OK) {
        std::cerr << "Errore preparazione UPSERT budget: " << sqlite3_errmsg(db) << std::endl;
        return;
    }

    sqlite3_bind_text(stmtUpsert, 1, mese.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_double(stmtUpsert, 2, importoBudget);
    sqlite3_bind_int(stmtUpsert, 3, categoriaId);

    if (sqlite3_step(stmtUpsert) == SQLITE_DONE) {
        std::cout << "Budget mensile salvato correttamente." << std::endl;
    } else {
        std::cerr << "Errore salvataggio budget: " << sqlite3_errmsg(db) << std::endl;
    }

    sqlite3_finalize(stmtUpsert);
}

void reportTotalePerCategoria(sqlite3* db) {
    sqlite3_stmt* stmt = nullptr;
    std::string query =
        "SELECT c.nome, COALESCE(SUM(s.importo), 0.0) AS totale "
        "FROM categorie c "
        "LEFT JOIN spese s ON c.id = s.categoria_id "
        "GROUP BY c.id, c.nome "
        "ORDER BY totale DESC, c.nome ASC;";

    if (sqlite3_prepare_v2(db, query.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        std::cerr << "Errore query report 1: " << sqlite3_errmsg(db) << std::endl;
        return;
    }

    std::cout << "\n=== REPORT 1: TOTALE SPESE PER CATEGORIA ===" << std::endl;
    std::cout << std::fixed << std::setprecision(2);

    bool almenoUna = false;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        almenoUna = true;
        const unsigned char* nomeTxt = sqlite3_column_text(stmt, 0);
        double totale = sqlite3_column_double(stmt, 1);

        std::string nome = nomeTxt ? reinterpret_cast<const char*>(nomeTxt) : "";
        std::cout << "- " << nome << ": " << totale << " EUR" << std::endl;
    }

    if (!almenoUna) {
        std::cout << "Nessuna categoria registrata nel database." << std::endl;
    }

    sqlite3_finalize(stmt);
}

void reportSpeseMensiliVsBudget(sqlite3* db) {
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

    std::string mese;
    std::cout << "\nInserisci il mese da analizzare (formato YYYY-MM): ";
    std::getline(std::cin, mese);
    mese = pulisciSpazi(mese);

    if (!formatoMeseValido(mese)) {
        std::cout << "Errore: il mese deve rispettare il formato YYYY-MM (es. 2025-01)." << std::endl;
        return;
    }

    sqlite3_stmt* stmt = nullptr;
    std::string query =
        "SELECT c.nome, b.importo AS budget_mensile, COALESCE(SUM(s.importo), 0.0) AS totale_speso "
        "FROM budget b "
        "JOIN categorie c ON b.categoria_id = c.id "
        "LEFT JOIN spese s ON s.categoria_id = c.id AND substr(s.data, 1, 7) = b.mese "
        "WHERE b.mese = ? "
        "GROUP BY c.id, c.nome, b.importo "
        "ORDER BY c.nome ASC;";

    if (sqlite3_prepare_v2(db, query.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        std::cerr << "Errore query report 2: " << sqlite3_errmsg(db) << std::endl;
        return;
    }

    sqlite3_bind_text(stmt, 1, mese.c_str(), -1, SQLITE_STATIC);

    std::cout << "\n=== REPORT 2: SPESE MENSILI VS BUDGET (" << mese << ") ===" << std::endl;
    std::cout << std::fixed << std::setprecision(2);

    bool trovato = false;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        trovato = true;
        const unsigned char* nomeTxt = sqlite3_column_text(stmt, 0);
        double budgetMensile = sqlite3_column_double(stmt, 1);
        double totaleSpeso = sqlite3_column_double(stmt, 2);

        std::string nome = nomeTxt ? reinterpret_cast<const char*>(nomeTxt) : "";
        std::cout << "- Categoria: " << nome
                  << " | Budget: " << budgetMensile << " EUR"
                  << " | Speso: " << totaleSpeso << " EUR";

        if (totaleSpeso > budgetMensile) {
            std::cout << "  >>> SUPERAMENTO BUDGET! <<<";
        } else {
            std::cout << "  [OK - Entro il budget]";
        }
        std::cout << std::endl;
    }

    if (!trovato) {
        std::cout << "Nessun budget definito per il mese " << mese << "." << std::endl;
    }

    sqlite3_finalize(stmt);
}

void reportElencoSpesePerData(sqlite3* db) {
    sqlite3_stmt* stmt = nullptr;
    std::string query =
        "SELECT s.id, s.data, c.nome, s.importo, COALESCE(s.descrizione, '-') "
        "FROM spese s "
        "JOIN categorie c ON s.categoria_id = c.id "
        "ORDER BY s.data ASC, s.id ASC;";

    if (sqlite3_prepare_v2(db, query.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        std::cerr << "Errore query report 3: " << sqlite3_errmsg(db) << std::endl;
        return;
    }

    std::cout << "\n=== REPORT 3: ELENCO COMPLETO SPESE ORDINATE PER DATA ===" << std::endl;
    std::cout << std::fixed << std::setprecision(2);

    bool almenoUna = false;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        almenoUna = true;
        int id = sqlite3_column_int(stmt, 0);
        const unsigned char* dataTxt = sqlite3_column_text(stmt, 1);
        const unsigned char* catTxt = sqlite3_column_text(stmt, 2);
        double importo = sqlite3_column_double(stmt, 3);
        const unsigned char* descTxt = sqlite3_column_text(stmt, 4);

        std::string data = dataTxt ? reinterpret_cast<const char*>(dataTxt) : "";
        std::string cat = catTxt ? reinterpret_cast<const char*>(catTxt) : "";
        std::string desc = descTxt ? reinterpret_cast<const char*>(descTxt) : "-";

        std::cout << "[" << data << "] #" << id
                  << " | " << cat
                  << " | " << importo << " EUR"
                  << " | Note: " << desc << std::endl;
    }

    if (!almenoUna) {
        std::cout << "Nessuna spesa registrata nel database." << std::endl;
    }

    sqlite3_finalize(stmt);
}

void moduloVisualizzaReport(sqlite3* db) {
    int sceltaReport = 0;

    do {
        std::cout << "\n--- MENU REPORT ---" << std::endl;
        std::cout << "1. Totale spese per categoria" << std::endl;
        std::cout << "2. Spese mensili vs Budget" << std::endl;
        std::cout << "3. Elenco completo delle spese ordinate per data" << std::endl;
        std::cout << "4. Torna al menu principale" << std::endl;
        std::cout << "Inserisci la tua scelta: ";
        std::cin >> sceltaReport;

        if (std::cin.fail()) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            sceltaReport = -1;
        }

        switch (sceltaReport) {
            case 1:
                reportTotalePerCategoria(db);
                break;
            case 2:
                reportSpeseMensiliVsBudget(db);
                break;
            case 3:
                reportElencoSpesePerData(db);
                break;
            case 4:
                std::cout << "Ritorno al menu principale..." << std::endl;
                break;
            default:
                std::cout << "Scelta non valida. Riprovare." << std::endl;
                break;
        }
    } while (sceltaReport != 4);
}

void mostraMenuPrincipale() {
    std::cout << "\nSISTEMA SPESE PERSONALI" << std::endl;
    std::cout << "1. Gestione Categorie" << std::endl;
    std::cout << "2. Inserisci Spesa" << std::endl;
    std::cout << "3. Definisci Budget Mensile" << std::endl;
    std::cout << "4. Visualizza Report" << std::endl;
    std::cout << "5. Esci" << std::endl;
    std::cout << "Inserisci la tua scelta: ";
}

int main() {
    sqlite3* db = nullptr;
    if (sqlite3_open("spese.db", &db) != SQLITE_OK) {
        std::cerr << "Errore apertura database: " << sqlite3_errmsg(db) << std::endl;
        return 1;
    }

    if (!inizializzaDatabase(db, "sql/database.sql")) {
        sqlite3_close(db);
        return 1;
    }

    std::cout << "==========================================" << std::endl;
    std::cout << "  BENVENUTO NEL SISTEMA SPESE PERSONALI   " << std::endl;
    std::cout << "  Connessione al database Jo Greg attiva! " << std::endl;
    std::cout << "==========================================" << std::endl;

    int scelta = 0;

    do {
        mostraMenuPrincipale();
        std::cin >> scelta;

        if (std::cin.fail()) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            scelta = -1;
        }

        switch (scelta) {
            case 1:
                moduloGestioneCategorie(db);
                break;
            case 2:
                moduloInserisciSpesa(db);
                break;
            case 3:
                moduloDefinisciBudget(db);
                break;
            case 4:
                moduloVisualizzaReport(db);
                break;
            case 5:
                std::cout << "Uscita dal programma. Arrivederci!" << std::endl;
                break;
            default:
                std::cout << "Scelta non valida. Riprovare." << std::endl;
                break;
        }
    } while (scelta != 5);

    sqlite3_close(db);
    return 0;
}