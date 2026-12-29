#pragma once

#include "GrupniTrening.h"
#include "KorisnickiNalog.h"
#include "ZahtjevZamjene.h"
#include "Zaposleni.h"

#include <ctime>
#include <filesystem>
#include <string>
#include <vector>

class UpravljanjeZamjenama
{
public:
    static std::vector<ZahtjevZamjene> ucitajZahtjeve(
        const std::filesystem::path& putanja = ZahtjevZamjene::PODRAZUMIJEVANA_PUTANJA);

    static void sacuvajZahtjeve(
        const std::vector<ZahtjevZamjene>& zahtjevi,
        const std::filesystem::path& putanja = ZahtjevZamjene::PODRAZUMIJEVANA_PUTANJA);

    static void ukloniSlobodanPersonalniSlotIOdbijZahtjeve(
        const std::string& korisnickoImeTrenera,
        std::time_t datumIVrijemePocetka,
        unsigned int trajanjeMinuti);

    static std::vector<Zaposleni> pronadjiSlobodneTrenere(
        const GrupniTrening& trening,
        const std::filesystem::path& putanjaTreninzi = "data/grupni_treninzi.txt",
        const std::filesystem::path& putanjaZaposleni = "data/zaposleni.txt",
        const std::filesystem::path& putanjaNalozi = "data/nalozi.txt");

    static std::vector<ZahtjevZamjene> pronadjiDostupneZahtjeveZaTrenera(
        const std::string& korisnickoImeTrenera,
        const std::filesystem::path& putanjaZahtjevi = ZahtjevZamjene::PODRAZUMIJEVANA_PUTANJA,
        const std::filesystem::path& putanjaTreninzi = "data/grupni_treninzi.txt",
        const std::filesystem::path& putanjaZaposleni = "data/zaposleni.txt",
        const std::filesystem::path& putanjaNalozi = "data/nalozi.txt");

    static std::vector<ZahtjevZamjene> pronadjiOtvoreneZahtjeve(
        const std::filesystem::path& putanjaZahtjevi = ZahtjevZamjene::PODRAZUMIJEVANA_PUTANJA,
        const std::filesystem::path& putanjaTreninzi = "data/grupni_treninzi.txt");

    static bool posaljiZahtjev(
        const std::string& korisnickoImeTrenera,
        int treningId,
        const std::string& razlog,
        std::string& poruka,
        const std::filesystem::path& putanjaZahtjevi = ZahtjevZamjene::PODRAZUMIJEVANA_PUTANJA,
        const std::filesystem::path& putanjaTreninzi = "data/grupni_treninzi.txt");

    static void posaljiZahtjevInteraktivno(
        const std::string& korisnickoImeTrenera,
        const std::filesystem::path& putanjaZahtjevi = ZahtjevZamjene::PODRAZUMIJEVANA_PUTANJA,
        const std::filesystem::path& putanjaTreninzi = "data/grupni_treninzi.txt");

    static bool povuciZahtjev(
        const std::string& korisnickoImeTrenera,
        int zahtjevId,
        std::string& poruka,
        const std::filesystem::path& putanjaZahtjevi = ZahtjevZamjene::PODRAZUMIJEVANA_PUTANJA);

    static void povuciZahtjevInteraktivno(
        const std::string& korisnickoImeTrenera,
        const std::filesystem::path& putanjaZahtjevi = ZahtjevZamjene::PODRAZUMIJEVANA_PUTANJA,
        const std::filesystem::path& putanjaTreninzi = "data/grupni_treninzi.txt");

    static bool prihvatiZahtjev(
        const std::string& korisnickoImeNovogTrenera,
        int zahtjevId,
        std::string& poruka,
        const std::filesystem::path& putanjaZahtjevi = ZahtjevZamjene::PODRAZUMIJEVANA_PUTANJA,
        const std::filesystem::path& putanjaTreninzi = "data/grupni_treninzi.txt",
        const std::filesystem::path& putanjaZaposleni = "data/zaposleni.txt",
        const std::filesystem::path& putanjaNalozi = "data/nalozi.txt",
        const std::filesystem::path& putanjaObavjestenja = "data/obavjestenja.txt",
        const std::filesystem::path& putanjaPrijave = "data/prijave_grupnih.txt");

    static void prikaziDostupneZamjeneZaTrenera(
        const std::string& korisnickoImeTrenera,
        const std::filesystem::path& putanjaZahtjevi = ZahtjevZamjene::PODRAZUMIJEVANA_PUTANJA,
        const std::filesystem::path& putanjaTreninzi = "data/grupni_treninzi.txt",
        const std::filesystem::path& putanjaZaposleni = "data/zaposleni.txt",
        const std::filesystem::path& putanjaNalozi = "data/nalozi.txt",
        const std::filesystem::path& putanjaObavjestenja = "data/obavjestenja.txt",
        const std::filesystem::path& putanjaPrijave = "data/prijave_grupnih.txt");

    static bool dodijeliZamjenuOdStraneUprave(
        int zahtjevId,
        const std::string& korisnickoImeNovogTrenera,
        std::string& poruka,
        const std::filesystem::path& putanjaZahtjevi = ZahtjevZamjene::PODRAZUMIJEVANA_PUTANJA,
        const std::filesystem::path& putanjaTreninzi = "data/grupni_treninzi.txt",
        const std::filesystem::path& putanjaZaposleni = "data/zaposleni.txt",
        const std::filesystem::path& putanjaNalozi = "data/nalozi.txt",
        const std::filesystem::path& putanjaObavjestenja = "data/obavjestenja.txt",
        const std::filesystem::path& putanjaPrijave = "data/prijave_grupnih.txt");

    static int otvoriZahtjeveZaDeaktiviranogTrenera(
        const std::string& korisnickoImeTrenera,
        const std::filesystem::path& putanjaZahtjevi = ZahtjevZamjene::PODRAZUMIJEVANA_PUTANJA,
        const std::filesystem::path& putanjaTreninzi = "data/grupni_treninzi.txt");

    static bool imaOtvorenZahtjevZaTrening(
        int treningId,
        const std::filesystem::path& putanjaZahtjevi = ZahtjevZamjene::PODRAZUMIJEVANA_PUTANJA);

    static bool oznaciZahtjevKaoIstekao(
        int treningId,
        const std::filesystem::path& putanjaZahtjevi = ZahtjevZamjene::PODRAZUMIJEVANA_PUTANJA);

    static void prikaziMeniTrenera(
        const KorisnickiNalog& prijavljeniNalog,
        const std::filesystem::path& putanjaZahtjevi = ZahtjevZamjene::PODRAZUMIJEVANA_PUTANJA,
        const std::filesystem::path& putanjaTreninzi = "data/grupni_treninzi.txt",
        const std::filesystem::path& putanjaZaposleni = "data/zaposleni.txt",
        const std::filesystem::path& putanjaNalozi = "data/nalozi.txt",
        const std::filesystem::path& putanjaObavjestenja = "data/obavjestenja.txt",
        const std::filesystem::path& putanjaPrijave = "data/prijave_grupnih.txt");

    static void prikaziMeniUprave(
        const std::filesystem::path& putanjaZahtjevi = ZahtjevZamjene::PODRAZUMIJEVANA_PUTANJA,
        const std::filesystem::path& putanjaTreninzi = "data/grupni_treninzi.txt",
        const std::filesystem::path& putanjaZaposleni = "data/zaposleni.txt",
        const std::filesystem::path& putanjaNalozi = "data/nalozi.txt",
        const std::filesystem::path& putanjaObavjestenja = "data/obavjestenja.txt",
        const std::filesystem::path& putanjaPrijave = "data/prijave_grupnih.txt");
};
