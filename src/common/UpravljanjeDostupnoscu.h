#pragma once

#include "KorisnickiNalog.h"
#include "TerminDostupnosti.h"

#include <cstddef>
#include <ctime>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

class UpravljanjeDostupnoscu
{
public:
    static std::vector<TerminDostupnosti> ucitajTermine(
        const std::filesystem::path& putanjaTermini = "data/termini_dostupnosti.txt");

    static bool imaPreklapanjeSaZauzetimTerminom(
        const std::string& trenerId,
        std::time_t pocetak,
        std::time_t kraj,
        const std::filesystem::path& putanjaTermini = "data/termini_dostupnosti.txt");

    static std::size_t odbijZahtjeveNaCekanjuZaTermin(
        int terminId,
        const std::string& porukaObavjestenja,
        std::time_t sada,
        const std::filesystem::path& putanjaZahtjevi = "data/zahtjevi_personalnih.txt",
        const std::filesystem::path& putanjaObavjestenja = "data/obavjestenja.txt");

    static bool dodajSlobodanTermin(
        const std::string& trenerId,
        std::time_t datum,
        std::time_t vrijemePocetka,
        std::time_t vrijemeKraja,
        std::string& poruka,
        const std::filesystem::path& putanjaTermini = "data/termini_dostupnosti.txt",
        const std::filesystem::path& putanjaTreninzi = "data/grupni_treninzi.txt",
        std::optional<std::time_t> referentnoVrijeme = std::nullopt);

    static bool izmijeniSlobodanTermin(
        const std::string& trenerId,
        int terminId,
        std::time_t noviDatum,
        std::time_t novoVrijemePocetka,
        std::time_t novoVrijemeKraja,
        std::string& poruka,
        const std::filesystem::path& putanjaTermini = "data/termini_dostupnosti.txt",
        const std::filesystem::path& putanjaTreninzi = "data/grupni_treninzi.txt",
        const std::filesystem::path& putanjaZahtjevi = "data/zahtjevi_personalnih.txt",
        const std::filesystem::path& putanjaObavjestenja = "data/obavjestenja.txt",
        std::optional<std::time_t> referentnoVrijeme = std::nullopt);

    static bool obrisiSlobodanTermin(
        const std::string& trenerId,
        int terminId,
        std::string& poruka,
        const std::filesystem::path& putanjaTermini = "data/termini_dostupnosti.txt",
        const std::filesystem::path& putanjaZahtjevi = "data/zahtjevi_personalnih.txt",
        const std::filesystem::path& putanjaObavjestenja = "data/obavjestenja.txt",
        std::optional<std::time_t> referentnoVrijeme = std::nullopt);

    static void ukloniSlobodneTermineIOdbijZahtjeveUIntervalu(
        const std::string& trenerId,
        std::time_t pocetak,
        std::time_t kraj,
        const std::filesystem::path& putanjaTermini = "data/termini_dostupnosti.txt",
        const std::filesystem::path& putanjaZahtjevi = "data/zahtjevi_personalnih.txt",
        const std::filesystem::path& putanjaObavjestenja = "data/obavjestenja.txt");

    static void prikaziDostupnostIRasporedTrenera(
        const std::string& trenerId,
        const std::filesystem::path& putanjaTermini = "data/termini_dostupnosti.txt",
        const std::filesystem::path& putanjaTreninzi = "data/grupni_treninzi.txt");

    static void prikaziMeniTrenera(
        const KorisnickiNalog& prijavljeniNalog,
        const std::filesystem::path& putanjaTermini = "data/termini_dostupnosti.txt",
        const std::filesystem::path& putanjaTreninzi = "data/grupni_treninzi.txt",
        const std::filesystem::path& putanjaZahtjevi = "data/zahtjevi_personalnih.txt",
        const std::filesystem::path& putanjaObavjestenja = "data/obavjestenja.txt");
};
