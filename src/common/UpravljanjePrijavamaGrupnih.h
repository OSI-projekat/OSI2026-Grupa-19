#pragma once

#include "GrupniTrening.h"
#include "KorisnickiNalog.h"
#include "ListaCekanja.h"
#include "PrijavaGrupnog.h"

#include <ctime>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

class UpravljanjePrijavamaGrupnih
{
public:
    static std::vector<PrijavaGrupnog> ucitajPrijave(
        const std::filesystem::path& putanjaPrijave = "data/prijave_grupnih.txt");

    static std::vector<ListaCekanja> ucitajListuCekanja(
        const std::filesystem::path& putanjaListaCekanja = "data/lista_cekanja.txt");

    static std::vector<GrupniTrening> prikaziSedmicniRasporedZaClana(
        const std::filesystem::path& putanjaTreninzi = "data/grupni_treninzi.txt",
        const std::filesystem::path& putanjaPrijave = "data/prijave_grupnih.txt",
        const std::filesystem::path& putanjaListaCekanja = "data/lista_cekanja.txt",
        const std::filesystem::path& putanjaZaposleni = "data/zaposleni.txt");

    static bool prijaviClanaNaTrening(
        int clanId,
        int treningId,
        std::string& poruka,
        const std::filesystem::path& putanjaTreninzi = "data/grupni_treninzi.txt",
        const std::filesystem::path& putanjaPrijave = "data/prijave_grupnih.txt",
        const std::filesystem::path& putanjaListaCekanja = "data/lista_cekanja.txt",
        const std::filesystem::path& putanjaClanarine = "data/clanarine.txt",
        const std::filesystem::path& putanjaZabrane = "data/zabrane.txt");

    static bool oslobodiMjestoZaListuCekanja(
        int treningId,
        const std::filesystem::path& putanjaTreninzi = "data/grupni_treninzi.txt",
        const std::filesystem::path& putanjaPrijave = "data/prijave_grupnih.txt",
        const std::filesystem::path& putanjaListaCekanja = "data/lista_cekanja.txt",
        const std::filesystem::path& putanjaObavjestenja = "data/obavjestenja.txt",
        const std::filesystem::path& putanjaConfig = "data/config.txt",
        std::optional<std::time_t> referentnoVrijeme = std::nullopt);

    static bool odjaviClanaSaTreninga(
        int clanId,
        int treningId,
        std::string& poruka,
        const std::filesystem::path& putanjaTreninzi = "data/grupni_treninzi.txt",
        const std::filesystem::path& putanjaPrijave = "data/prijave_grupnih.txt",
        const std::filesystem::path& putanjaListaCekanja = "data/lista_cekanja.txt",
        const std::filesystem::path& putanjaObavjestenja = "data/obavjestenja.txt",
        const std::filesystem::path& putanjaConfig = "data/config.txt");

    static bool potvrdiPonudjenoMjesto(
        int clanId,
        int treningId,
        std::string& poruka,
        const std::filesystem::path& putanjaTreninzi = "data/grupni_treninzi.txt",
        const std::filesystem::path& putanjaPrijave = "data/prijave_grupnih.txt",
        const std::filesystem::path& putanjaListaCekanja = "data/lista_cekanja.txt",
        const std::filesystem::path& putanjaObavjestenja = "data/obavjestenja.txt",
        const std::filesystem::path& putanjaConfig = "data/config.txt",
        const std::filesystem::path& putanjaClanarine = "data/clanarine.txt",
        const std::filesystem::path& putanjaZabrane = "data/zabrane.txt");

    static bool odbijPonudjenoMjesto(
        int clanId,
        int treningId,
        std::string& poruka,
        const std::filesystem::path& putanjaTreninzi = "data/grupni_treninzi.txt",
        const std::filesystem::path& putanjaPrijave = "data/prijave_grupnih.txt",
        const std::filesystem::path& putanjaListaCekanja = "data/lista_cekanja.txt",
        const std::filesystem::path& putanjaObavjestenja = "data/obavjestenja.txt",
        const std::filesystem::path& putanjaConfig = "data/config.txt");

    static bool odjaviSaListeCekanja(
        int clanId,
        int treningId,
        std::string& poruka,
        const std::filesystem::path& putanjaTreninzi = "data/grupni_treninzi.txt",
        const std::filesystem::path& putanjaPrijave = "data/prijave_grupnih.txt",
        const std::filesystem::path& putanjaListaCekanja = "data/lista_cekanja.txt",
        const std::filesystem::path& putanjaObavjestenja = "data/obavjestenja.txt",
        const std::filesystem::path& putanjaConfig = "data/config.txt");

    static void obradiIstekPonuda(
        std::time_t sada,
        const std::filesystem::path& putanjaTreninzi = "data/grupni_treninzi.txt",
        const std::filesystem::path& putanjaPrijave = "data/prijave_grupnih.txt",
        const std::filesystem::path& putanjaListaCekanja = "data/lista_cekanja.txt",
        const std::filesystem::path& putanjaObavjestenja = "data/obavjestenja.txt",
        const std::filesystem::path& putanjaConfig = "data/config.txt");

    static void prikaziMeniClana(
        const KorisnickiNalog& prijavljeniNalog,
        const std::filesystem::path& putanjaClanovi = "data/clanovi.txt",
        const std::filesystem::path& putanjaTreninzi = "data/grupni_treninzi.txt",
        const std::filesystem::path& putanjaPrijave = "data/prijave_grupnih.txt",
        const std::filesystem::path& putanjaListaCekanja = "data/lista_cekanja.txt",
        const std::filesystem::path& putanjaClanarine = "data/clanarine.txt",
        const std::filesystem::path& putanjaZabrane = "data/zabrane.txt",
        const std::filesystem::path& putanjaZaposleni = "data/zaposleni.txt",
        const std::filesystem::path& putanjaObavjestenja = "data/obavjestenja.txt",
        const std::filesystem::path& putanjaConfig = "data/config.txt");
};
