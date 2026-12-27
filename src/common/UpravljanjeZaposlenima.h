#pragma once

#include "KorisnickiNalog.h"
#include "Zaposleni.h"

#include <filesystem>
#include <string>
#include <vector>

class UpravljanjeZaposlenima
{
public:
    static std::vector<Zaposleni> ucitajZaposlene(
        const std::filesystem::path& putanjaZaposleni = "data/zaposleni.txt");

    static void prikaziListuZaposlenih(
        const std::filesystem::path& putanjaNalozi = "data/nalozi.txt",
        const std::filesystem::path& putanjaZaposleni = "data/zaposleni.txt");

    static void prikaziMeniUpravljanjaNalozima(
        KorisnickiNalog& prijavljeniNalog,
        const std::filesystem::path& putanjaNalozi = "data/nalozi.txt",
        const std::filesystem::path& putanjaZaposleni = "data/zaposleni.txt");

    static void obradiDeaktivacijuTrenera(const std::string& korisnickoImeTrenera);
};
