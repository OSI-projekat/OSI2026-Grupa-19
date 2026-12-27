#pragma once

#include "Clan.h"

#include <filesystem>
#include <vector>

class UpravljanjeClanovima
{
public:
    static std::vector<Clan> ucitajClanove(
        const std::filesystem::path& putanjaClanovi = "data/clanovi.txt");

    static void registrujNovogClana(
        const std::filesystem::path& putanjaClanovi = "data/clanovi.txt",
        const std::filesystem::path& putanjaNalozi = "data/nalozi.txt");

    static void izmijeniPodatkeClana(
        const std::filesystem::path& putanjaClanovi = "data/clanovi.txt",
        const std::filesystem::path& putanjaNalozi = "data/nalozi.txt");
};
