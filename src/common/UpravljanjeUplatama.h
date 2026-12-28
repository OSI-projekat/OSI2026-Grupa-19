#pragma once

#include <filesystem>

class UpravljanjeUplatama
{
public:
    static void evidentirajUplatu(
        const std::filesystem::path& putanjaClanovi = "data/clanovi.txt",
        const std::filesystem::path& putanjaPaketi = "data/paketi.txt",
        const std::filesystem::path& putanjaClanarine = "data/clanarine.txt",
        const std::filesystem::path& putanjaUplate = "data/uplate.txt",
        const std::filesystem::path& putanjaNalozi = "data/nalozi.txt",
        const std::filesystem::path& putanjaZaposleni = "data/zaposleni.txt");

    static void prebaciPreostaleTermine(
        const std::string& stariTrener,
        int clanId,
        const std::filesystem::path& putanjaClanarine = "data/clanarine.txt",
        const std::filesystem::path& putanjaNalozi = "data/nalozi.txt",
        const std::filesystem::path& putanjaZaposleni = "data/zaposleni.txt");

    static void prikaziPrebacivanjePreostalihTermina(
        const std::filesystem::path& putanjaClanarine = "data/clanarine.txt",
        const std::filesystem::path& putanjaNalozi = "data/nalozi.txt",
        const std::filesystem::path& putanjaZaposleni = "data/zaposleni.txt");
};
