#pragma once

#include "KorisnickiNalog.h"
#include "Prisustvo.h"

#include <ctime>
#include <filesystem>
#include <optional>
#include <string>
#include <utility>
#include <vector>

class UpravljanjePrisustvom
{
public:
    static std::vector<Prisustvo> ucitajPrisustva(
        const std::filesystem::path& putanjaPrisustva = "data/prisustva.txt");

    static bool evidentirajPrisustvo(
        int treningId,
        const std::vector<std::pair<int, bool>>& prisutnostClanova,
        std::string& poruka,
        const std::filesystem::path& putanjaTreninzi = "data/grupni_treninzi.txt",
        const std::filesystem::path& putanjaPrijave = "data/prijave_grupnih.txt",
        const std::filesystem::path& putanjaListaCekanja = "data/lista_cekanja.txt",
        const std::filesystem::path& putanjaClanovi = "data/clanovi.txt",
        const std::filesystem::path& putanjaPrisustva = "data/prisustva.txt",
        const std::filesystem::path& putanjaZabrane = "data/zabrane.txt",
        const std::filesystem::path& putanjaObavjestenja = "data/obavjestenja.txt",
        const std::filesystem::path& putanjaConfig = "data/config.txt",
        std::optional<std::time_t> referentnoVrijeme = std::nullopt);

    static void azurirajNedolaskeIZabrane(
        std::time_t sada,
        const std::filesystem::path& putanjaClanovi = "data/clanovi.txt",
        const std::filesystem::path& putanjaZabrane = "data/zabrane.txt");

    static void prikaziMeniTrenera(
        const KorisnickiNalog& prijavljeniNalog,
        const std::filesystem::path& putanjaTreninzi = "data/grupni_treninzi.txt",
        const std::filesystem::path& putanjaPrijave = "data/prijave_grupnih.txt",
        const std::filesystem::path& putanjaListaCekanja = "data/lista_cekanja.txt",
        const std::filesystem::path& putanjaClanovi = "data/clanovi.txt",
        const std::filesystem::path& putanjaPrisustva = "data/prisustva.txt",
        const std::filesystem::path& putanjaZabrane = "data/zabrane.txt",
        const std::filesystem::path& putanjaObavjestenja = "data/obavjestenja.txt",
        const std::filesystem::path& putanjaConfig = "data/config.txt");
};
