#pragma once

#include "Clan.h"
#include "KorisnickiNalog.h"
#include "ZapisNapretka.h"

#include <ctime>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

struct AktivniKlijentTrenera
{
    Clan clan;
    std::string nazivPaketa;
    int preostaloTermina = 0;
};

class UpravljanjeNapretkom
{
public:
    static std::vector<ZapisNapretka> ucitajZapise(
        const std::filesystem::path& putanjaNapredak = "data/napredak.txt");

    static std::vector<ZapisNapretka> ucitajZapiseZaClana(
        int clanId,
        const std::filesystem::path& putanjaNapredak = "data/napredak.txt");

    static std::vector<ZapisNapretka> ucitajZapiseZaPrijavljenogClana(
        const KorisnickiNalog& prijavljeniNalog,
        const std::filesystem::path& putanjaClanovi = "data/clanovi.txt",
        const std::filesystem::path& putanjaNapredak = "data/napredak.txt");

    static std::vector<AktivniKlijentTrenera> pronadjiAktivneKlijenteTrenera(
        const std::string& trenerId,
        const std::filesystem::path& putanjaClanovi = "data/clanovi.txt",
        const std::filesystem::path& putanjaClanarine = "data/clanarine.txt");

    static bool imaAktivnogKlijenta(
        const std::string& trenerId,
        int clanId,
        const std::filesystem::path& putanjaClanarine = "data/clanarine.txt");

    static std::vector<AktivniKlijentTrenera> filtrirajKlijentePoImenu(
        const std::vector<AktivniKlijentTrenera>& klijenti,
        const std::string& pojam);

    static bool dodajZapisNapretka(
        const std::string& trenerId,
        int clanId,
        std::time_t datum,
        double tjelesnaMasa,
        double procenatMasti,
        double misicnaMasa,
        double obimGrudi,
        double obimStruka,
        double obimKukova,
        const std::string& planTreninga,
        std::string& poruka,
        const std::filesystem::path& putanjaNapredak = "data/napredak.txt",
        const std::filesystem::path& putanjaClanarine = "data/clanarine.txt",
        std::optional<std::time_t> referentnoVrijeme = std::nullopt);

    static void prikaziIstorijuIPlan(const std::vector<ZapisNapretka>& zapisi);

    static void prikaziMeniTrenera(
        const KorisnickiNalog& prijavljeniNalog,
        const std::filesystem::path& putanjaClanovi = "data/clanovi.txt",
        const std::filesystem::path& putanjaClanarine = "data/clanarine.txt",
        const std::filesystem::path& putanjaNapredak = "data/napredak.txt");

    static void prikaziPregledClana(
        const KorisnickiNalog& prijavljeniNalog,
        const std::filesystem::path& putanjaClanovi = "data/clanovi.txt",
        const std::filesystem::path& putanjaNapredak = "data/napredak.txt");
};
