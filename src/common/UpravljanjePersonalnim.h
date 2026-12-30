#pragma once

#include "KorisnickiNalog.h"
#include "ZahtjevPersonalnog.h"

#include <cstddef>
#include <ctime>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

class UpravljanjePersonalnim
{
public:
    static std::vector<ZahtjevPersonalnog> ucitajZahtjeve(
        const std::filesystem::path& putanjaZahtjevi = "data/zahtjevi_personalnih.txt");

    static bool posaljiZahtjev(
        int clanId,
        int terminId,
        std::string& poruka,
        const std::filesystem::path& putanjaTermini = "data/termini_dostupnosti.txt",
        const std::filesystem::path& putanjaZahtjevi = "data/zahtjevi_personalnih.txt",
        const std::filesystem::path& putanjaClanarine = "data/clanarine.txt",
        const std::filesystem::path& putanjaClanovi = "data/clanovi.txt",
        const std::filesystem::path& putanjaObavjestenja = "data/obavjestenja.txt",
        std::optional<std::time_t> referentnoVrijeme = std::nullopt);

    static bool povuciZahtjev(
        int clanId,
        int zahtjevId,
        std::string& poruka,
        const std::filesystem::path& putanjaZahtjevi = "data/zahtjevi_personalnih.txt");

    static bool prihvatiZahtjev(
        const std::string& trenerId,
        int zahtjevId,
        std::string& poruka,
        const std::filesystem::path& putanjaTermini = "data/termini_dostupnosti.txt",
        const std::filesystem::path& putanjaZahtjevi = "data/zahtjevi_personalnih.txt",
        const std::filesystem::path& putanjaClanarine = "data/clanarine.txt",
        const std::filesystem::path& putanjaClanovi = "data/clanovi.txt",
        const std::filesystem::path& putanjaObavjestenja = "data/obavjestenja.txt",
        std::optional<std::time_t> referentnoVrijeme = std::nullopt);

    static bool odbijZahtjev(
        const std::string& trenerId,
        int zahtjevId,
        const std::string& porukaTrenera,
        std::string& poruka,
        const std::filesystem::path& putanjaTermini = "data/termini_dostupnosti.txt",
        const std::filesystem::path& putanjaZahtjevi = "data/zahtjevi_personalnih.txt",
        const std::filesystem::path& putanjaObavjestenja = "data/obavjestenja.txt",
        std::optional<std::time_t> referentnoVrijeme = std::nullopt);

    static bool predloziDrugiTermin(
        const std::string& trenerId,
        int zahtjevId,
        int predlozeniTerminId,
        const std::string& porukaTrenera,
        std::string& poruka,
        const std::filesystem::path& putanjaTermini = "data/termini_dostupnosti.txt",
        const std::filesystem::path& putanjaZahtjevi = "data/zahtjevi_personalnih.txt",
        const std::filesystem::path& putanjaObavjestenja = "data/obavjestenja.txt",
        std::optional<std::time_t> referentnoVrijeme = std::nullopt);

    static bool prihvatiPrijedlogNovogTermina(
        int clanId,
        int zahtjevId,
        std::string& poruka,
        const std::filesystem::path& putanjaTermini = "data/termini_dostupnosti.txt",
        const std::filesystem::path& putanjaZahtjevi = "data/zahtjevi_personalnih.txt",
        const std::filesystem::path& putanjaClanarine = "data/clanarine.txt",
        const std::filesystem::path& putanjaClanovi = "data/clanovi.txt",
        const std::filesystem::path& putanjaObavjestenja = "data/obavjestenja.txt",
        std::optional<std::time_t> referentnoVrijeme = std::nullopt);

    static bool odbijPrijedlogNovogTermina(
        int clanId,
        int zahtjevId,
        std::string& poruka,
        const std::filesystem::path& putanjaTermini = "data/termini_dostupnosti.txt",
        const std::filesystem::path& putanjaZahtjevi = "data/zahtjevi_personalnih.txt",
        const std::filesystem::path& putanjaClanovi = "data/clanovi.txt",
        const std::filesystem::path& putanjaObavjestenja = "data/obavjestenja.txt",
        std::optional<std::time_t> referentnoVrijeme = std::nullopt);

    static bool otkaziTreningOdStraneClana(
        int clanId,
        int zahtjevId,
        std::string& poruka,
        const std::filesystem::path& putanjaTermini = "data/termini_dostupnosti.txt",
        const std::filesystem::path& putanjaZahtjevi = "data/zahtjevi_personalnih.txt",
        const std::filesystem::path& putanjaClanarine = "data/clanarine.txt",
        const std::filesystem::path& putanjaClanovi = "data/clanovi.txt",
        const std::filesystem::path& putanjaObavjestenja = "data/obavjestenja.txt",
        std::optional<std::time_t> referentnoVrijeme = std::nullopt);

    static bool otkaziTreningOdStraneTrenera(
        const std::string& trenerId,
        int zahtjevId,
        std::string& poruka,
        const std::filesystem::path& putanjaTermini = "data/termini_dostupnosti.txt",
        const std::filesystem::path& putanjaZahtjevi = "data/zahtjevi_personalnih.txt",
        const std::filesystem::path& putanjaClanarine = "data/clanarine.txt",
        const std::filesystem::path& putanjaObavjestenja = "data/obavjestenja.txt",
        std::optional<std::time_t> referentnoVrijeme = std::nullopt);

    static std::size_t odbijZahtjeveZaTermin(
        int terminId,
        const std::string& porukaObavjestenja,
        std::time_t sada,
        const std::filesystem::path& putanjaZahtjevi = "data/zahtjevi_personalnih.txt",
        const std::filesystem::path& putanjaObavjestenja = "data/obavjestenja.txt");

    static int otkaziBuduceTreningeDeaktiviranogTrenera(
        const std::string& trenerId,
        const std::filesystem::path& putanjaTermini = "data/termini_dostupnosti.txt",
        const std::filesystem::path& putanjaZahtjevi = "data/zahtjevi_personalnih.txt",
        const std::filesystem::path& putanjaClanarine = "data/clanarine.txt",
        const std::filesystem::path& putanjaObavjestenja = "data/obavjestenja.txt",
        std::optional<std::time_t> referentnoVrijeme = std::nullopt);

    static bool imaPotvrdjenTreningDanas(
        int clanId,
        std::time_t sada,
        const std::filesystem::path& putanjaZahtjevi = "data/zahtjevi_personalnih.txt",
        const std::filesystem::path& putanjaTermini = "data/termini_dostupnosti.txt");

    static void prikaziMeniClana(
        const KorisnickiNalog& prijavljeniNalog,
        const std::filesystem::path& putanjaClanovi = "data/clanovi.txt",
        const std::filesystem::path& putanjaTermini = "data/termini_dostupnosti.txt",
        const std::filesystem::path& putanjaZahtjevi = "data/zahtjevi_personalnih.txt",
        const std::filesystem::path& putanjaClanarine = "data/clanarine.txt",
        const std::filesystem::path& putanjaZaposleni = "data/zaposleni.txt",
        const std::filesystem::path& putanjaObavjestenja = "data/obavjestenja.txt");

    static void prikaziMeniTrenera(
        const KorisnickiNalog& prijavljeniNalog,
        const std::filesystem::path& putanjaClanovi = "data/clanovi.txt",
        const std::filesystem::path& putanjaTermini = "data/termini_dostupnosti.txt",
        const std::filesystem::path& putanjaZahtjevi = "data/zahtjevi_personalnih.txt",
        const std::filesystem::path& putanjaClanarine = "data/clanarine.txt",
        const std::filesystem::path& putanjaObavjestenja = "data/obavjestenja.txt");
};
