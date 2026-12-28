#pragma once

#include "GrupniTrening.h"
#include "KorisnickiNalog.h"

#include <ctime>
#include <filesystem>
#include <string>
#include <vector>

class UpravljanjeGrupnimTreninzima
{
public:
    static std::vector<GrupniTrening> ucitajTreninge(
        const std::filesystem::path& putanja = "data/grupni_treninzi.txt");

    static void sacuvajTreninge(
        const std::vector<GrupniTrening>& treninzi,
        const std::filesystem::path& putanja = "data/grupni_treninzi.txt");

    static bool imaPreklapanjeSaPersonalnimTreningom(
        const std::string& korisnickoImeTrenera,
        std::time_t datumIVrijemePocetka,
        unsigned int trajanjeMinuti);

    static std::vector<std::string> getPrijavljeneClanove(int treningId);

    static std::vector<std::string> getClanoveNaListiCekanja(int treningId);

    static bool validirajTermin(
        const std::string& korisnickoImeTrenera,
        const std::string& tipTreninga,
        std::time_t datumIVrijemePocetka,
        unsigned int trajanjeMinuti,
        unsigned int minUcesnika,
        unsigned int maxUcesnika,
        const std::vector<GrupniTrening>& postojeciTreninzi,
        std::string& porukaGreske,
        int ignorisaniTreningId = -1,
        const std::filesystem::path& putanjaZaposleni = "data/zaposleni.txt");

    static void dodajTermin(
        const std::string& korisnickoImeTrenera,
        const std::filesystem::path& putanja = "data/grupni_treninzi.txt",
        const std::filesystem::path& putanjaZaposleni = "data/zaposleni.txt");

    static void izmijeniTermin(
        const std::string& korisnickoImeTrenera,
        const std::filesystem::path& putanja = "data/grupni_treninzi.txt",
        const std::filesystem::path& putanjaZaposleni = "data/zaposleni.txt",
        const std::filesystem::path& putanjaObavjestenja = "data/obavjestenja.txt");

    static void ukloniTermin(
        const std::string& korisnickoImeTrenera,
        const std::filesystem::path& putanja = "data/grupni_treninzi.txt",
        const std::filesystem::path& putanjaObavjestenja = "data/obavjestenja.txt");

    static void prikaziSedmicniRasporedTrenera(
        const std::string& korisnickoImeTrenera,
        const std::filesystem::path& putanja = "data/grupni_treninzi.txt");

    static void prikaziMeniTrenera(
        const KorisnickiNalog& prijavljeniNalog,
        const std::filesystem::path& putanja = "data/grupni_treninzi.txt",
        const std::filesystem::path& putanjaZaposleni = "data/zaposleni.txt",
        const std::filesystem::path& putanjaObavjestenja = "data/obavjestenja.txt");
};
