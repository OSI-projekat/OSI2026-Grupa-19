#include "UpravljanjePrisustvom.h"
#include "Clan.h"
#include "FormatPodatka.h"
#include "GrupniTrening.h"
#include "ListaCekanja.h"
#include "Obavjestenje.h"
#include "PrijavaGrupnog.h"
#include "SkladisteFajlova.h"
#include "Unos.h"
#include "UpravljanjeClanovima.h"
#include "UpravljanjeGrupnimTreninzima.h"
#include "UpravljanjePrijavamaGrupnih.h"
#include "Vrijeme.h"

#include <algorithm>
#include <cstddef>
#include <iostream>
#include <set>
#include <stdexcept>
#include <unordered_map>

namespace
{
    constexpr long GRANICA_PROZORA_DANA = 30;
    constexpr int TRAJANJE_ZABRANE_DANA = 7;
    constexpr std::size_t MAKSIMUM_NEDOLAZAKA = 3;

    std::time_t vrijemeZavrsetkaTreninga(const GrupniTrening& trening)
    {
        return trening.getDatumIVrijemePocetka() +
               static_cast<std::time_t>(trening.getTrajanjeMinuti()) * 60;
    }

    bool jeZavrsenTreningTrenera(const GrupniTrening& trening,
                                 const std::string& korisnickoImeTrenera,
                                 std::time_t sada)
    {
        return trening.getKorisnickoImeTrenera() == korisnickoImeTrenera &&
               trening.getStatus() == "zakazan" &&
               vrijemeZavrsetkaTreninga(trening) <= sada;
    }

    bool parsirajDatumZabrane(const std::string& tekst, std::time_t& rezultat, bool& samoDatum)
    {
        if (vrijeme::parsirajVrijeme(tekst, rezultat))
        {
            samoDatum = false;
            return true;
        }
        if (vrijeme::parsirajDatum(tekst, rezultat))
        {
            samoDatum = true;
            return true;
        }
        return false;
    }

    void ukloniIstekleZabraneIzFajla(const std::set<int>& clanIdsZaReset,
                                     std::time_t sada,
                                     const std::filesystem::path& putanjaZabrane)
    {
        if (clanIdsZaReset.empty())
        {
            return;
        }

        SkladisteFajlova::izmijeniRedove(putanjaZabrane, [&](std::vector<std::string>& redovi)
        {
            auto it = redovi.begin();
            while (it != redovi.end())
            {
                std::vector<std::string> polja = FormatPodatka::razdvojiRed(*it);
                if (polja.size() != 3)
                {
                    ++it;
                    continue;
                }

                std::size_t procitano = 0;
                int id = std::stoi(polja[0], &procitano);
                if (procitano != polja[0].size() || clanIdsZaReset.find(id) == clanIdsZaReset.end())
                {
                    ++it;
                    continue;
                }

                std::time_t datumDo = 0;
                bool doSamoDatum = false;
                if (!parsirajDatumZabrane(polja[2], datumDo, doSamoDatum))
                {
                    ++it;
                    continue;
                }

                bool istekla = doSamoDatum
                    ? (!vrijeme::istiDan(datumDo, sada) && datumDo < sada)
                    : (datumDo <= sada);
                if (istekla)
                {
                    it = redovi.erase(it);
                }
                else
                {
                    ++it;
                }
            }
        });
    }

    bool osvjeziStanjeNedolazakaClana(Clan& clan, std::time_t sada, bool& zabranaIstekla)
    {
        zabranaIstekla = false;
        bool promijenjeno = false;

        if (clan.getStatusZabrane() == "aktivna")
        {
            if (clan.getDatumIstekaZabrane() <= sada)
            {
                clan.setStatusZabrane("nema");
                clan.setDatumIstekaZabrane(0);
                clan.setDatumiNedolazaka({});
                zabranaIstekla = true;
                promijenjeno = true;
            }
            return promijenjeno;
        }

        std::vector<std::time_t> datumi = clan.getDatumiNedolazaka();
        if (datumi.empty())
        {
            return false;
        }

        std::sort(datumi.begin(), datumi.end());
        std::size_t pocetnaVelicina = datumi.size();

        // Period od 30 dana računa se od najstarijeg nedolaska u prozoru;
        // kada on izađe iz prozora, novi period počinje od sljedećeg nedolaska.
        while (!datumi.empty() && vrijeme::razlikaUDanima(datumi.front(), sada) > GRANICA_PROZORA_DANA)
        {
            datumi.erase(datumi.begin());
        }

        if (datumi.size() != pocetnaVelicina || datumi != clan.getDatumiNedolazaka())
        {
            clan.setDatumiNedolazaka(datumi);
            promijenjeno = true;
        }

        return promijenjeno;
    }

    void upisiZabranuUFajl(int clanId,
                           std::time_t datumOd,
                           std::time_t datumDo,
                           const std::filesystem::path& putanjaZabrane)
    {
        std::string noviRed = FormatPodatka::spojiRed({
            std::to_string(clanId),
            vrijeme::formatirajVrijeme(datumOd),
            vrijeme::formatirajVrijeme(datumDo)
        });

        SkladisteFajlova::izmijeniRedove(putanjaZabrane, [&](std::vector<std::string>& redovi)
        {
            redovi.push_back(noviRed);
        });
    }

    std::vector<int> ukloniClanaSaTreningaIListeCekanjaUPeriodu(
        int clanId,
        std::time_t pocetakPerioda,
        std::time_t krajPerioda,
        const std::filesystem::path& putanjaTreninzi,
        const std::filesystem::path& putanjaPrijave,
        const std::filesystem::path& putanjaListaCekanja)
    {
        std::unordered_map<int, GrupniTrening> mapaTreninga;
        for (const GrupniTrening& trening : UpravljanjeGrupnimTreninzima::ucitajTreninge(putanjaTreninzi))
        {
            mapaTreninga.emplace(trening.getId(), trening);
        }

        auto jeUPerioduZabrane = [&](int treningId) -> bool
        {
            auto it = mapaTreninga.find(treningId);
            if (it == mapaTreninga.end())
            {
                return false;
            }
            const GrupniTrening& trening = it->second;
            return trening.getStatus() == "zakazan" &&
                   trening.getDatumIVrijemePocetka() > pocetakPerioda &&
                   trening.getDatumIVrijemePocetka() <= krajPerioda;
        };

        std::vector<int> oslobodjeniTreninzi;

        SkladisteFajlova::izmijeniRedove(putanjaPrijave, [&](std::vector<std::string>& redovi)
        {
            for (std::string& red : redovi)
            {
                PrijavaGrupnog prijava = PrijavaGrupnog::izReda(red);
                if (prijava.getClanId() == clanId &&
                    prijava.getStatus() == "prijavljen" &&
                    jeUPerioduZabrane(prijava.getTreningId()))
                {
                    prijava.setStatus("odjavljen");
                    red = prijava.uRed();
                    oslobodjeniTreninzi.push_back(prijava.getTreningId());
                }
            }
        });

        SkladisteFajlova::izmijeniRedove(putanjaListaCekanja, [&](std::vector<std::string>& redovi)
        {
            auto it = redovi.begin();
            while (it != redovi.end())
            {
                ListaCekanja zapis = ListaCekanja::izReda(*it);
                if (zapis.getClanId() == clanId &&
                    (zapis.getStatus() == "ceka" || zapis.getStatus() == "ponudjeno") &&
                    jeUPerioduZabrane(zapis.getTreningId()))
                {
                    if (zapis.getStatus() == "ponudjeno")
                    {
                        oslobodjeniTreninzi.push_back(zapis.getTreningId());
                    }
                    it = redovi.erase(it);
                }
                else
                {
                    ++it;
                }
            }
        });

        return oslobodjeniTreninzi;
    }
}

std::vector<Prisustvo> UpravljanjePrisustvom::ucitajPrisustva(
    const std::filesystem::path& putanjaPrisustva)
{
    std::vector<std::string> redovi = SkladisteFajlova::procitajRedove(putanjaPrisustva);
    std::vector<Prisustvo> prisustva;
    prisustva.reserve(redovi.size());

    for (const std::string& red : redovi)
    {
        prisustva.push_back(Prisustvo::izReda(red));
    }

    return prisustva;
}

bool UpravljanjePrisustvom::evidentirajPrisustvo(
    int treningId,
    const std::vector<std::pair<int, bool>>& prisutnostClanova,
    std::string& poruka,
    const std::filesystem::path& putanjaTreninzi,
    const std::filesystem::path& putanjaPrijave,
    const std::filesystem::path& putanjaListaCekanja,
    const std::filesystem::path& putanjaClanovi,
    const std::filesystem::path& putanjaPrisustva,
    const std::filesystem::path& putanjaZabrane,
    const std::filesystem::path& putanjaObavjestenja,
    const std::filesystem::path& putanjaConfig,
    std::optional<std::time_t> referentnoVrijeme)
{
    if (treningId <= 0)
    {
        poruka = "Neispravan ID grupnog treninga.";
        return false;
    }

    std::time_t sada = referentnoVrijeme.has_value()
        ? referentnoVrijeme.value()
        : vrijeme::trenutnoVrijeme();

    std::optional<GrupniTrening> izabraniTrening = std::nullopt;
    for (const GrupniTrening& trening : UpravljanjeGrupnimTreninzima::ucitajTreninge(putanjaTreninzi))
    {
        if (trening.getId() == treningId)
        {
            izabraniTrening = trening;
            break;
        }
    }

    if (!izabraniTrening.has_value())
    {
        poruka = "Greška: grupni trening sa izabranim ID-om nije pronađen.";
        return false;
    }

    if (izabraniTrening->getStatus() != "zakazan")
    {
        poruka = "Greška: prisustvo je moguće evidentirati samo za zakazan grupni trening.";
        return false;
    }

    if (vrijemeZavrsetkaTreninga(*izabraniTrening) > sada)
    {
        poruka = "Greška: grupni trening još uvijek nije završen.";
        return false;
    }

    std::unordered_map<int, bool> mapaPrisustva;
    for (const auto& par : prisutnostClanova)
    {
        mapaPrisustva[par.first] = par.second;
    }

    std::vector<std::pair<int, std::string>> evidentiraniZapisi;
    std::vector<int> odsutniClanovi;
    bool nepotpunaEvidencija = false;
    int nedostajuciClanId = 0;

    SkladisteFajlova::izmijeniRedove(putanjaPrijave, [&](std::vector<std::string>& redovi)
    {
        for (const std::string& red : redovi)
        {
            PrijavaGrupnog prijava = PrijavaGrupnog::izReda(red);
            if (prijava.getTreningId() == treningId && prijava.getStatus() == "prijavljen")
            {
                if (mapaPrisustva.find(prijava.getClanId()) == mapaPrisustva.end())
                {
                    nepotpunaEvidencija = true;
                    nedostajuciClanId = prijava.getClanId();
                    return;
                }
            }
        }

        for (std::string& red : redovi)
        {
            PrijavaGrupnog prijava = PrijavaGrupnog::izReda(red);
            if (prijava.getTreningId() == treningId && prijava.getStatus() == "prijavljen")
            {
                bool prisutan = mapaPrisustva[prijava.getClanId()];
                std::string noviStatus = prisutan ? "prisutan" : "odsutan";
                prijava.setStatus(noviStatus);
                red = prijava.uRed();
                evidentiraniZapisi.push_back({prijava.getClanId(), noviStatus});
                if (!prisutan)
                {
                    odsutniClanovi.push_back(prijava.getClanId());
                }
            }
        }
    });

    if (nepotpunaEvidencija)
    {
        poruka = "Greška: nije označeno prisustvo za člana sa ID-om " +
                 std::to_string(nedostajuciClanId) + ".";
        return false;
    }

    if (evidentiraniZapisi.empty())
    {
        poruka = "Za izabrani grupni trening nema prijavljenih članova.";
        return false;
    }

    SkladisteFajlova::izmijeniRedove(putanjaPrisustva, [&](std::vector<std::string>& redovi)
    {
        int najveciId = 0;
        for (const std::string& red : redovi)
        {
            Prisustvo p = Prisustvo::izReda(red);
            if (p.getId() > najveciId)
            {
                najveciId = p.getId();
            }
        }

        for (const auto& zapis : evidentiraniZapisi)
        {
            ++najveciId;
            Prisustvo novoPrisustvo(najveciId, treningId, zapis.first, zapis.second, sada);
            redovi.push_back(novoPrisustvo.uRed());
        }
    });

    SkladisteFajlova::izmijeniRedove(putanjaTreninzi, [&](std::vector<std::string>& redovi)
    {
        for (std::string& red : redovi)
        {
            GrupniTrening trening = GrupniTrening::izReda(red);
            if (trening.getId() == treningId)
            {
                trening.setStatus("odrzan");
                red = trening.uRed();
                break;
            }
        }
    });

    if (odsutniClanovi.empty())
    {
        poruka = "Evidencija prisustva je sačuvana. Svi prijavljeni članovi su označeni kao prisutni.";
        return true;
    }

    std::set<int> odsutniSkup(odsutniClanovi.begin(), odsutniClanovi.end());
    std::set<int> clanoviSaIsteklomZabranom;
    std::vector<std::pair<int, std::time_t>> novozabranjeniClanovi;

    SkladisteFajlova::izmijeniRedove(putanjaClanovi, [&](std::vector<std::string>& redovi)
    {
        for (std::string& red : redovi)
        {
            Clan clan = Clan::izReda(red);
            if (odsutniSkup.find(clan.getId()) == odsutniSkup.end())
            {
                continue;
            }

            bool zabranaIstekla = false;
            osvjeziStanjeNedolazakaClana(clan, sada, zabranaIstekla);
            if (zabranaIstekla)
            {
                clanoviSaIsteklomZabranom.insert(clan.getId());
            }

            std::vector<std::time_t> datumi = clan.getDatumiNedolazaka();
            datumi.push_back(izabraniTrening->getDatumIVrijemePocetka());
            std::sort(datumi.begin(), datumi.end());
            while (!datumi.empty() &&
                   vrijeme::razlikaUDanima(datumi.front(), sada) > GRANICA_PROZORA_DANA)
            {
                datumi.erase(datumi.begin());
            }
            clan.setDatumiNedolazaka(datumi);

            if (clan.getStatusZabrane() != "aktivna" &&
                clan.getBrojPropustenihTreninga() >= MAKSIMUM_NEDOLAZAKA)
            {
                std::time_t datumIsteka = vrijeme::dodajDane(sada, TRAJANJE_ZABRANE_DANA);
                clan.setStatusZabrane("aktivna");
                clan.setDatumIstekaZabrane(datumIsteka);
                novozabranjeniClanovi.push_back({clan.getId(), datumIsteka});
            }

            red = clan.uRed();
        }
    });

    ukloniIstekleZabraneIzFajla(clanoviSaIsteklomZabranom, sada, putanjaZabrane);

    std::vector<int> oslobodjeniTreninzi;
    for (const auto& par : novozabranjeniClanovi)
    {
        int zabranjeniClanId = par.first;
        std::time_t datumIsteka = par.second;

        upisiZabranuUFajl(zabranjeniClanId, sada, datumIsteka, putanjaZabrane);
        for (int oslobodjeniId : ukloniClanaSaTreningaIListeCekanjaUPeriodu(
                 zabranjeniClanId,
                 sada,
                 datumIsteka,
                 putanjaTreninzi,
                 putanjaPrijave,
                 putanjaListaCekanja))
        {
            oslobodjeniTreninzi.push_back(oslobodjeniId);
        }        

        std::string tekstObavjestenja =
            "Izrečena vam je 7-dnevna zabrana prijave na grupne treninge zbog 3 nedolaska u roku od 30 dana. "
            "Zabrana traje do " + vrijeme::formatirajVrijeme(datumIsteka) +
            ". Uklonjeni ste sa svih grupnih treninga i lista čekanja u tom periodu.";
        Obavjestenje::posaljiObavjestenje(
            std::to_string(zabranjeniClanId),
            "clan",
            tekstObavjestenja,
            sada,
            putanjaObavjestenja);
    }

    // mjesta se nude tek kada su svi članovi sa zabranom uklonjeni sa lista čekanja
    for (int oslobodjeniId : oslobodjeniTreninzi)
    {
        UpravljanjePrijavamaGrupnih::oslobodiMjestoZaListuCekanja(
            oslobodjeniId,
            putanjaTreninzi,
            putanjaPrijave,
            putanjaListaCekanja,
            putanjaObavjestenja,
            putanjaConfig,
            sada);
    }
    poruka = "Evidencija prisustva je sačuvana. Broj odsutnih članova: " +
             std::to_string(odsutniClanovi.size()) + ".";
    if (!novozabranjeniClanovi.empty())
    {
        poruka += " Aktivirana je 7-dnevna zabrana prijave za " +
                  std::to_string(novozabranjeniClanovi.size()) + " člana/članova.";
    }
    return true;
}

void UpravljanjePrisustvom::azurirajNedolaskeIZabrane(
    std::time_t sada,
    const std::filesystem::path& putanjaClanovi,
    const std::filesystem::path& putanjaZabrane)
{
    std::set<int> clanoviSaIsteklomZabranom;

    SkladisteFajlova::izmijeniRedove(putanjaClanovi, [&](std::vector<std::string>& redovi)
    {
        for (std::string& red : redovi)
        {
            Clan clan = Clan::izReda(red);
            bool zabranaIstekla = false;
            if (osvjeziStanjeNedolazakaClana(clan, sada, zabranaIstekla))
            {
                red = clan.uRed();
                if (zabranaIstekla)
                {
                    clanoviSaIsteklomZabranom.insert(clan.getId());
                }
            }
        }
    });

    ukloniIstekleZabraneIzFajla(clanoviSaIsteklomZabranom, sada, putanjaZabrane);
}

void UpravljanjePrisustvom::prikaziMeniTrenera(
    const KorisnickiNalog& prijavljeniNalog,
    const std::filesystem::path& putanjaTreninzi,
    const std::filesystem::path& putanjaPrijave,
    const std::filesystem::path& putanjaListaCekanja,
    const std::filesystem::path& putanjaClanovi,
    const std::filesystem::path& putanjaPrisustva,
    const std::filesystem::path& putanjaZabrane,
    const std::filesystem::path& putanjaObavjestenja,
    const std::filesystem::path& putanjaConfig)
{
    std::time_t sada = vrijeme::trenutnoVrijeme();
    std::vector<GrupniTrening> sviTreninzi = UpravljanjeGrupnimTreninzima::ucitajTreninge(putanjaTreninzi);
    std::vector<GrupniTrening> zavrseniTreninzi;

    for (const GrupniTrening& trening : sviTreninzi)
    {
        if (jeZavrsenTreningTrenera(trening, prijavljeniNalog.getKorisnickoIme(), sada))
        {
            zavrseniTreninzi.push_back(trening);
        }
    }

    if (zavrseniTreninzi.empty())
    {
        std::cout << "Nemate završenih grupnih treninga za evidentiranje prisustva.\n";
        unos::pauziraj();
        unos::ocistiEkran();
        return;
    }

    std::sort(zavrseniTreninzi.begin(),
              zavrseniTreninzi.end(),
              [](const GrupniTrening& a, const GrupniTrening& b)
              {
                  if (a.getDatumIVrijemePocetka() != b.getDatumIVrijemePocetka())
                  {
                      return a.getDatumIVrijemePocetka() < b.getDatumIVrijemePocetka();
                  }
                  return a.getId() < b.getId();
              });

    std::cout << "\n=== Završeni grupni treninzi ===\n";
    for (const GrupniTrening& trening : zavrseniTreninzi)
    {
        std::cout << "[ID: " << trening.getId() << "] "
                  << vrijeme::formatirajVrijeme(trening.getDatumIVrijemePocetka())
                  << " (" << trening.getTrajanjeMinuti() << " min) | "
                  << trening.getTipTreninga() << "\n";
    }

    int treningId = unos::unesiCijeliBroj(
        "\nUnesite ID treninga za evidentiranje prisustva (0 za povratak): ",
        0,
        1000000);
    if (treningId == 0)
    {
        unos::ocistiEkran();
        return;
    }

    bool pronadjen = false;
    for (const GrupniTrening& trening : zavrseniTreninzi)
    {
        if (trening.getId() == treningId)
        {
            pronadjen = true;
            break;
        }
    }

    if (!pronadjen)
    {
        std::cout << "Greška: trening sa ID-om " << treningId
                  << " nije na listi vaših završenih treninga.\n";
        unos::pauziraj();
        unos::ocistiEkran();
        return;
    }

    std::unordered_map<int, Clan> mapaClanova;
    for (const Clan& clan : UpravljanjeClanovima::ucitajClanove(putanjaClanovi))
    {
        mapaClanova.emplace(clan.getId(), clan);
    }

    std::vector<int> prijavljeniClanIds;
    for (const PrijavaGrupnog& prijava : UpravljanjePrijavamaGrupnih::ucitajPrijave(putanjaPrijave))
    {
        if (prijava.getTreningId() == treningId && prijava.getStatus() == "prijavljen")
        {
            prijavljeniClanIds.push_back(prijava.getClanId());
        }
    }

    if (prijavljeniClanIds.empty())
    {
        std::cout << "Za izabrani grupni trening nema prijavljenih članova.\n";
        unos::pauziraj();
        unos::ocistiEkran();
        return;
    }

    std::cout << "\n--- Prijavljeni članovi ---\n";
    for (std::size_t i = 0; i < prijavljeniClanIds.size(); ++i)
    {
        int clanId = prijavljeniClanIds[i];
        auto it = mapaClanova.find(clanId);
        std::cout << "  " << (i + 1) << ". ID: " << clanId;
        if (it != mapaClanova.end())
        {
            std::cout << " | " << it->second.getIme() << " " << it->second.getPrezime()
                      << " (" << it->second.getBrojKartice() << ")";
        }
        std::cout << "\n";
    }

    std::cout << "\nOznačite prisustvo za svakog člana:\n";
    std::vector<std::pair<int, bool>> prisutnostClanova;
    prisutnostClanova.reserve(prijavljeniClanIds.size());

    for (std::size_t i = 0; i < prijavljeniClanIds.size(); ++i)
    {
        int clanId = prijavljeniClanIds[i];
        auto it = mapaClanova.find(clanId);
        std::cout << (i + 1) << ". ";
        if (it != mapaClanova.end())
        {
            std::cout << it->second.getIme() << " " << it->second.getPrezime()
                      << " (ID: " << clanId << ")";
        }
        else
        {
            std::cout << "Član ID: " << clanId;
        }
        std::cout << "\n";

        int izborPrisustva = unos::unesiCijeliBroj(
            "  Status (1 - Prisutan, 2 - Odsutan): ",
            1,
            2);
        prisutnostClanova.push_back({clanId, izborPrisustva == 1});
    }

    int potvrda = unos::prikaziMeni(
        "Potvrda evidencije prisustva za trening ID " + std::to_string(treningId),
        {"Potvrdi i sačuvaj"},
        "Odustani");
    if (potvrda == 0)
    {
        std::cout << "Evidentiranje prisustva je otkazano.\n";
        unos::pauziraj();
        unos::ocistiEkran();
        return;
    }

    std::string poruka;
    evidentirajPrisustvo(
        treningId,
        prisutnostClanova,
        poruka,
        putanjaTreninzi,
        putanjaPrijave,
        putanjaListaCekanja,
        putanjaClanovi,
        putanjaPrisustva,
        putanjaZabrane,
        putanjaObavjestenja,
        putanjaConfig);
    std::cout << poruka << "\n";

    unos::pauziraj();
    unos::ocistiEkran();
}
