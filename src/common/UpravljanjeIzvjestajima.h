#pragma once

#include <array>
#include <ctime>
#include <filesystem>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

struct PeriodIzvjestaja
{
    bool jeMjesecni = false;
    int dan = 0;
    int mjesec = 0;
    int godina = 0;
    int brojDana = 1;
    std::time_t pocetak = 0;
    std::time_t kraj = 0;
    std::string oznaka;
};

struct StavkaPrihodaPaketa
{
    int paketId = 0;
    std::string nazivPaketa;
    std::string tipPaketa;
    int brojUplata = 0;
    double ukupanIznos = 0.0;
};

struct IzvjestajPrihoda
{
    std::vector<StavkaPrihodaPaketa> stavke;
    int ukupnoUplata = 0;
    double ukupanPrihod = 0.0;
};

struct IzvjestajPosjecenosti
{
    std::array<int, 24> ulasciPoSatu{};
    int ukupnoUlazaka = 0;
    int brojDana = 1;
};

struct StavkaPopunjenostiTreninga
{
    int treningId = 0;
    std::string tipTreninga;
    std::string korisnickoImeTrenera;
    std::time_t datumIVrijemePocetka = 0;
    int brojPrijavljenih = 0;
    unsigned int maxUcesnika = 0;
    double procenatPopunjenosti = 0.0;
};

struct IzvjestajPopunjenosti
{
    std::vector<StavkaPopunjenostiTreninga> stavke;
    double prosjecnaPopunjenost = 0.0;
};

struct StavkaTreningaTrenera
{
    std::string korisnickoImeTrenera;
    std::string imeIPrezime;
    int brojGrupnih = 0;
    int brojPersonalnih = 0;
    int ukupno = 0;
};

struct IzvjestajTreningaPoTreneru
{
    std::vector<StavkaTreningaTrenera> stavke;
    int ukupnoGrupnih = 0;
    int ukupnoPersonalnih = 0;
    int ukupnoSvih = 0;
};

class UpravljanjeIzvjestajima
{
public:
    static bool parsirajMjesecIGodinu(const std::string& tekst, int& mjesec, int& godina);

    static PeriodIzvjestaja kreirajDnevniPeriod(std::time_t datum);

    static PeriodIzvjestaja kreirajMjesecniPeriod(int mjesec, int godina);

    static IzvjestajPrihoda generisiIzvjestajPrihoda(
        const PeriodIzvjestaja& period,
        const std::filesystem::path& putanjaUplate = "data/uplate.txt",
        const std::filesystem::path& putanjaClanarine = "data/clanarine.txt");

    static IzvjestajPosjecenosti generisiIzvjestajPosjecenosti(
        const PeriodIzvjestaja& period,
        const std::filesystem::path& putanjaPosjete = "data/posjete.txt");

    static IzvjestajPopunjenosti generisiIzvjestajPopunjenosti(
        const PeriodIzvjestaja& period,
        const std::filesystem::path& putanjaTreninzi = "data/grupni_treninzi.txt",
        const std::filesystem::path& putanjaPrijave = "data/prijave_grupnih.txt");

    static std::unordered_map<std::string, int> prebrojOdrzanePersonalneTreningePoTreneru(
        const PeriodIzvjestaja& period,
        std::time_t referentnoVrijeme,
        const std::filesystem::path& putanjaZahtjeviPersonalnih = "data/zahtjevi_personalnih.txt",
        const std::filesystem::path& putanjaTerminiDostupnosti = "data/termini_dostupnosti.txt");

    static IzvjestajTreningaPoTreneru generisiIzvjestajTreningaPoTreneru(
        const PeriodIzvjestaja& period,
        const std::filesystem::path& putanjaTreninzi = "data/grupni_treninzi.txt",
        const std::filesystem::path& putanjaZaposleni = "data/zaposleni.txt",
        const std::filesystem::path& putanjaZahtjeviPersonalnih = "data/zahtjevi_personalnih.txt",
        const std::filesystem::path& putanjaTerminiDostupnosti = "data/termini_dostupnosti.txt",
        std::optional<std::time_t> referentnoVrijeme = std::nullopt);

    static void prikaziMeniUprave(
        const std::filesystem::path& putanjaUplate = "data/uplate.txt",
        const std::filesystem::path& putanjaClanarine = "data/clanarine.txt",
        const std::filesystem::path& putanjaPosjete = "data/posjete.txt",
        const std::filesystem::path& putanjaTreninzi = "data/grupni_treninzi.txt",
        const std::filesystem::path& putanjaPrijave = "data/prijave_grupnih.txt",
        const std::filesystem::path& putanjaZaposleni = "data/zaposleni.txt",
        const std::filesystem::path& putanjaZahtjeviPersonalnih = "data/zahtjevi_personalnih.txt",
        const std::filesystem::path& putanjaTerminiDostupnosti = "data/termini_dostupnosti.txt");
};
