#include "UpravljanjePrijavamaGrupnih.h"
#include "Clan.h"
#include "Clanarina.h"
#include "Dogadjaji.h"
#include "FormatPodatka.h"
#include "Konfiguracija.h"
#include "Obavjestenje.h"
#include "OtkazivanjeTreninga.h"
#include "SkladisteFajlova.h"
#include "Unos.h"
#include "UpravljanjeClanovima.h"
#include "UpravljanjeGrupnimTreninzima.h"
#include "UpravljanjeZaposlenima.h"
#include "Vrijeme.h"
#include "Zaposleni.h"

#include <algorithm>
#include <cstddef>
#include <ctime>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <unordered_map>

namespace
{
    std::time_t pocetakTekuceSedmice(std::time_t referentnoVrijeme)
    {
        std::tm* lokalno = std::localtime(&referentnoVrijeme);
        if (lokalno == nullptr)
        {
            throw std::runtime_error("Greška pri određivanju tekuće sedmice.");
        }

        int danaOdPonedjeljka = (lokalno->tm_wday == 0) ? 6 : (lokalno->tm_wday - 1);
        return vrijeme::dodajDane(referentnoVrijeme, -danaOdPonedjeljka);
    }

    std::string nazivDanaUSedmici(long pomakOdPonedjeljka)
    {
        switch (pomakOdPonedjeljka)
        {
        case 0:
            return "Ponedjeljak";
        case 1:
            return "Utorak";
        case 2:
            return "Srijeda";
        case 3:
            return "Četvrtak";
        case 4:
            return "Petak";
        case 5:
            return "Subota";
        case 6:
            return "Nedjelja";
        default:
            return "";
        }
    }

    std::unordered_map<std::string, std::string> napraviMapuTrenera(
        const std::filesystem::path& putanjaZaposleni)
    {
        std::unordered_map<std::string, std::string> treneri;
        for (const Zaposleni& z : UpravljanjeZaposlenima::ucitajZaposlene(putanjaZaposleni))
        {
            std::string punoIme = z.getIme() + " " + z.getPrezime();
            if (!z.getIme().empty() || !z.getPrezime().empty())
            {
                treneri[z.getKorisnickoIme()] = punoIme + " (" + z.getKorisnickoIme() + ")";
            }
            else
            {
                treneri[z.getKorisnickoIme()] = z.getKorisnickoIme();
            }
        }
        return treneri;
    }

    std::optional<Clan> pronadjiClanaPoKorisnickomImenu(
        const std::string& korisnickoIme,
        const std::filesystem::path& putanjaClanovi)
    {
        for (const Clan& clan : UpravljanjeClanovima::ucitajClanove(putanjaClanovi))
        {
            if (clan.getKorisnickoIme() == korisnickoIme)
            {
                return clan;
            }
        }
        return std::nullopt;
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

    bool provjeriAktivnuZabranu(int clanId,
                                std::time_t sada,
                                const std::filesystem::path& putanjaZabrane,
                                std::string& porukaGreske)
    {
        std::vector<std::string> redovi = SkladisteFajlova::procitajRedove(putanjaZabrane);
        std::time_t najkasnijaZabrana = 0;

        for (const std::string& red : redovi)
        {
            std::vector<std::string> polja = FormatPodatka::razdvojiRed(red);
            if (polja.size() != 3)
            {
                throw std::invalid_argument("Neispravan format reda u fajlu zabrana.");
            }

            std::size_t procitano = 0;
            int id = std::stoi(polja[0], &procitano);
            if (procitano != polja[0].size() || id <= 0)
            {
                throw std::invalid_argument("Neispravan ID člana u fajlu zabrana.");
            }

            std::time_t datumOd = 0;
            std::time_t datumDo = 0;
            bool odSamoDatum = false;
            bool doSamoDatum = false;
            if (!parsirajDatumZabrane(polja[1], datumOd, odSamoDatum) ||
                !parsirajDatumZabrane(polja[2], datumDo, doSamoDatum))
            {
                throw std::invalid_argument("Neispravan format datuma u fajlu zabrana.");
            }

            if (id != clanId)
            {
                continue;
            }

            bool pocela = (datumOd <= sada) || (odSamoDatum && vrijeme::istiDan(datumOd, sada));
            bool nijeIstekla = doSamoDatum
                ? (datumDo >= sada || vrijeme::istiDan(datumDo, sada))
                : (datumDo > sada);

            if (pocela && nijeIstekla && datumDo > najkasnijaZabrana)
            {
                najkasnijaZabrana = datumDo;
            }
        }

        if (najkasnijaZabrana > 0)
        {
            porukaGreske = "Prijava odbijena: imate aktivnu zabranu prijave na grupne treninge do " +
                           vrijeme::formatirajDatum(najkasnijaZabrana);
            return false;
        }

        return true;
    }

    bool clanarinaJeVazeca(const Clanarina& clanarina, std::time_t sada)
    {
        if (!clanarina.jeAktivna())
        {
            return false;
        }

        if (clanarina.getDatumPocetka() > sada &&
            !vrijeme::istiDan(clanarina.getDatumPocetka(), sada))
        {
            return false;
        }

        if (clanarina.getTip() == "trajanje")
        {
            return clanarina.getDatumIsteka() >= sada;
        }
        if (clanarina.getTip() == "dolasci")
        {
            return clanarina.getPreostaloDolasaka() > 0;
        }
        return clanarina.getPreostaloTermina() > 0;
    }

    bool provjeriClanarinuZaGrupne(int clanId,
                                   std::time_t sada,
                                   const std::filesystem::path& putanjaClanarine,
                                   std::string& porukaGreske)
    {
        std::vector<std::string> redovi = SkladisteFajlova::procitajRedove(putanjaClanarine);
        bool imaVazecuBezGrupnih = false;
        bool imaZamrznutu = false;

        for (const std::string& red : redovi)
        {
            Clanarina clanarina = Clanarina::izReda(red);
            if (clanarina.getClanId() != clanId)
            {
                continue;
            }

            if (clanarina.getStatus() == "zamrznuta" || clanarina.getStatus() == "zamrznut")
            {
                imaZamrznutu = true;
                continue;
            }

            if (!clanarinaJeVazeca(clanarina, sada))
            {
                continue;
            }

            if (clanarina.imaGrupneTreninge())
            {
                return true;
            }

            imaVazecuBezGrupnih = true;
        }

        if (imaVazecuBezGrupnih)
        {
            porukaGreske = "Prijava odbijena: vaša aktivna članarina ne uključuje pravo na grupne treninge.";
        }
        else if (imaZamrznutu)
        {
            porukaGreske = "Prijava odbijena: vaša članarina je trenutno zamrznuta.";
        }
        else
        {
            porukaGreske = "Prijava odbijena: nemate važeću aktivnu članarinu za grupne treninge.";
        }
        return false;
    }

    constexpr long long DVA_SATA_SEKUNDI = 2LL * 3600LL;

    std::optional<GrupniTrening> pronadjiTreningPoId(
        int treningId,
        const std::filesystem::path& putanjaTreninzi)
    {
        for (const GrupniTrening& trening : UpravljanjeGrupnimTreninzima::ucitajTreninge(putanjaTreninzi))
        {
            if (trening.getId() == treningId)
            {
                return trening;
            }
        }
        return std::nullopt;
    }

    std::unordered_map<int, GrupniTrening> napraviMapuTreninga(
        const std::filesystem::path& putanjaTreninzi)
    {
        std::unordered_map<int, GrupniTrening> mapa;
        for (const GrupniTrening& trening : UpravljanjeGrupnimTreninzima::ucitajTreninge(putanjaTreninzi))
        {
            mapa.emplace(trening.getId(), trening);
        }
        return mapa;
    }

    bool jePonudaIstekla(const ListaCekanja& zapis,
                         const std::unordered_map<int, GrupniTrening>& mapaTreninga,
                         std::time_t sada,
                         bool& treningAktivanUBuducnosti)
    {
        auto it = mapaTreninga.find(zapis.getTreningId());
        if (it == mapaTreninga.end())
        {
            treningAktivanUBuducnosti = false;
            return true;
        }

        const GrupniTrening& trening = it->second;
        treningAktivanUBuducnosti =
            (trening.getStatus() == "zakazan") && (trening.getDatumIVrijemePocetka() > sada);

        if (!treningAktivanUBuducnosti)
        {
            return true;
        }

        return sada > zapis.getRokPotvrde();
    }

    struct StavkaListeCekanjaClana
    {
        GrupniTrening trening;
        ListaCekanja zapis;
        std::size_t pozicija;
    };

    void prikaziMojeTreningeIListuCekanja(
        int clanId,
        const std::filesystem::path& putanjaTreninzi,
        const std::filesystem::path& putanjaPrijave,
        const std::filesystem::path& putanjaListaCekanja,
        const std::filesystem::path& putanjaZaposleni,
        std::vector<GrupniTrening>& mojiPrijavljeni,
        std::vector<StavkaListeCekanjaClana>& mojaListaCekanja)
    {
        mojiPrijavljeni.clear();
        mojaListaCekanja.clear();

        std::unordered_map<int, GrupniTrening> mapaTreninga = napraviMapuTreninga(putanjaTreninzi);
        std::unordered_map<std::string, std::string> imenaTrenera = napraviMapuTrenera(putanjaZaposleni);
        std::vector<PrijavaGrupnog> svePrijave = UpravljanjePrijavamaGrupnih::ucitajPrijave(putanjaPrijave);
        std::vector<ListaCekanja> svaLista = UpravljanjePrijavamaGrupnih::ucitajListuCekanja(putanjaListaCekanja);

        std::time_t sada = vrijeme::trenutnoVrijeme();
        std::time_t ponedjeljak = pocetakTekuceSedmice(sada);

        for (const PrijavaGrupnog& prijava : svePrijave)
        {
            if (prijava.getClanId() != clanId || prijava.getStatus() != "prijavljen")
            {
                continue;
            }

            auto it = mapaTreninga.find(prijava.getTreningId());
            if (it == mapaTreninga.end())
            {
                continue;
            }

            const GrupniTrening& trening = it->second;
            if (trening.getStatus() == "zakazan" && trening.getDatumIVrijemePocetka() > sada)
            {
                mojiPrijavljeni.push_back(trening);
            }
        }

        std::sort(mojiPrijavljeni.begin(),
                  mojiPrijavljeni.end(),
                  [](const GrupniTrening& a, const GrupniTrening& b)
                  {
                      if (a.getDatumIVrijemePocetka() != b.getDatumIVrijemePocetka())
                      {
                          return a.getDatumIVrijemePocetka() < b.getDatumIVrijemePocetka();
                      }
                      return a.getId() < b.getId();
                  });

        std::unordered_map<int, std::vector<ListaCekanja>> aktivniRedoviPoTreningu;
        for (const ListaCekanja& zapis : svaLista)
        {
            if (zapis.getStatus() == "ceka" || zapis.getStatus() == "ponudjeno")
            {
                aktivniRedoviPoTreningu[zapis.getTreningId()].push_back(zapis);
            }
        }

        for (auto& par : aktivniRedoviPoTreningu)
        {
            std::stable_sort(par.second.begin(),
                             par.second.end(),
                             [](const ListaCekanja& a, const ListaCekanja& b)
                             {
                                 return a.getVrijemeDodavanja() < b.getVrijemeDodavanja();
                             });

            auto itTrening = mapaTreninga.find(par.first);
            if (itTrening == mapaTreninga.end())
            {
                continue;
            }

            const GrupniTrening& trening = itTrening->second;
            if (trening.getStatus() != "zakazan" || trening.getDatumIVrijemePocetka() <= sada)
            {
                continue;
            }

            for (std::size_t i = 0; i < par.second.size(); ++i)
            {
                if (par.second[i].getClanId() == clanId)
                {
                    mojaListaCekanja.push_back({trening, par.second[i], i + 1});
                    break;
                }
            }
        }

        std::sort(mojaListaCekanja.begin(),
                  mojaListaCekanja.end(),
                  [](const StavkaListeCekanjaClana& a, const StavkaListeCekanjaClana& b)
                  {
                      if (a.trening.getDatumIVrijemePocetka() != b.trening.getDatumIVrijemePocetka())
                      {
                          return a.trening.getDatumIVrijemePocetka() < b.trening.getDatumIVrijemePocetka();
                      }
                      return a.trening.getId() < b.trening.getId();
                  });

        std::cout << "\n=== Moji prijavljeni grupni treninzi ===\n";
        if (mojiPrijavljeni.empty())
        {
            std::cout << "Nemate aktivnih prijava na grupne treninge.\n";
        }
        else
        {
            for (const GrupniTrening& trening : mojiPrijavljeni)
            {
                long danIndeks =
                    ((vrijeme::razlikaUDanima(ponedjeljak, trening.getDatumIVrijemePocetka()) % 7) + 7) % 7;
                auto itTrener = imenaTrenera.find(trening.getKorisnickoImeTrenera());
                std::string prikazTrenera = (itTrener != imenaTrenera.end())
                    ? itTrener->second
                    : trening.getKorisnickoImeTrenera();

                std::cout << "[ID: " << trening.getId() << "] "
                          << nazivDanaUSedmici(danIndeks) << ", "
                          << vrijeme::formatirajVrijeme(trening.getDatumIVrijemePocetka())
                          << " (" << trening.getTrajanjeMinuti() << " min) | "
                          << "Tip: " << trening.getTipTreninga()
                          << " | Trener: " << prikazTrenera << "\n";
            }
        }

        std::cout << "\n=== Moja lista čekanja ===\n";
        if (mojaListaCekanja.empty())
        {
            std::cout << "Niste ni na jednoj listi čekanja.\n";
        }
        else
        {
            for (const StavkaListeCekanjaClana& stavka : mojaListaCekanja)
            {
                long danIndeks =
                    ((vrijeme::razlikaUDanima(ponedjeljak, stavka.trening.getDatumIVrijemePocetka()) % 7) + 7) % 7;
                auto itTrener = imenaTrenera.find(stavka.trening.getKorisnickoImeTrenera());
                std::string prikazTrenera = (itTrener != imenaTrenera.end())
                    ? itTrener->second
                    : stavka.trening.getKorisnickoImeTrenera();

                std::cout << "[ID: " << stavka.trening.getId() << "] "
                          << nazivDanaUSedmici(danIndeks) << ", "
                          << vrijeme::formatirajVrijeme(stavka.trening.getDatumIVrijemePocetka())
                          << " (" << stavka.trening.getTrajanjeMinuti() << " min) | "
                          << "Tip: " << stavka.trening.getTipTreninga()
                          << " | Trener: " << prikazTrenera;

                if (stavka.zapis.getStatus() == "ponudjeno")
                {
                    std::cout << " | [PONUĐENO MJESTO - rok potvrde: "
                              << vrijeme::formatirajVrijeme(stavka.zapis.getRokPotvrde()) << "]";
                }
                else
                {
                    std::cout << " | Pozicija na listi čekanja: " << stavka.pozicija;
                }
                std::cout << "\n";
            }
        }
    }
}

std::vector<PrijavaGrupnog> UpravljanjePrijavamaGrupnih::ucitajPrijave(
    const std::filesystem::path& putanjaPrijave)
{
    std::vector<std::string> redovi = SkladisteFajlova::procitajRedove(putanjaPrijave);
    std::vector<PrijavaGrupnog> prijave;
    prijave.reserve(redovi.size());

    for (const std::string& red : redovi)
    {
        prijave.push_back(PrijavaGrupnog::izReda(red));
    }

    return prijave;
}

std::vector<ListaCekanja> UpravljanjePrijavamaGrupnih::ucitajListuCekanja(
    const std::filesystem::path& putanjaListaCekanja)
{
    std::vector<std::string> redovi = SkladisteFajlova::procitajRedove(putanjaListaCekanja);
    std::vector<ListaCekanja> lista;
    lista.reserve(redovi.size());

    for (const std::string& red : redovi)
    {
        lista.push_back(ListaCekanja::izReda(red));
    }

    return lista;
}

std::vector<GrupniTrening> UpravljanjePrijavamaGrupnih::prikaziSedmicniRasporedZaClana(
    const std::filesystem::path& putanjaTreninzi,
    const std::filesystem::path& putanjaPrijave,
    const std::filesystem::path& putanjaListaCekanja,
    const std::filesystem::path& putanjaZaposleni)
{
    std::vector<GrupniTrening> sviTreninzi = UpravljanjeGrupnimTreninzima::ucitajTreninge(putanjaTreninzi);
    std::vector<PrijavaGrupnog> svePrijave = ucitajPrijave(putanjaPrijave);
    std::vector<ListaCekanja> svaListaCekanja = ucitajListuCekanja(putanjaListaCekanja);
    std::unordered_map<std::string, std::string> imenaTrenera = napraviMapuTrenera(putanjaZaposleni);

    std::unordered_map<int, unsigned int> brojPrijavljenih;
    for (const PrijavaGrupnog& prijava : svePrijave)
    {
        if (prijava.getStatus() == "prijavljen")
        {
            ++brojPrijavljenih[prijava.getTreningId()];
        }
    }

    std::unordered_map<int, std::size_t> brojNaCekanju;
    std::unordered_map<int, unsigned int> brojPonudjenih;
    for (const ListaCekanja& zapis : svaListaCekanja)
    {
        if (zapis.getStatus() == "ceka")
        {
            ++brojNaCekanju[zapis.getTreningId()];
        }
        else if (zapis.getStatus() == "ponudjeno")
        {
            ++brojNaCekanju[zapis.getTreningId()];
            ++brojPonudjenih[zapis.getTreningId()];
        }
    }

    std::time_t sada = vrijeme::trenutnoVrijeme();
    std::time_t nedjelja = vrijeme::dodajDane(sada, 6);

    std::vector<GrupniTrening> dostupniTreninzi;
    for (const GrupniTrening& trening : sviTreninzi)
    {
        if (trening.getStatus() != "zakazan" || trening.getDatumIVrijemePocetka() <= sada)
        {
            continue;
        }

        long razlikaDana = vrijeme::razlikaUDanima(sada, trening.getDatumIVrijemePocetka());
        if (razlikaDana >= 0 && razlikaDana <= 6)
        {
            dostupniTreninzi.push_back(trening);
        }
    }

    std::sort(dostupniTreninzi.begin(),
              dostupniTreninzi.end(),
              [](const GrupniTrening& a, const GrupniTrening& b)
              {
                  if (a.getDatumIVrijemePocetka() != b.getDatumIVrijemePocetka())
                  {
                      return a.getDatumIVrijemePocetka() < b.getDatumIVrijemePocetka();
                  }
                  return a.getId() < b.getId();
              });

    std::cout << "\n=== Sedmični raspored grupnih treninga ("
              << vrijeme::formatirajDatum(sada) << " - "
              << vrijeme::formatirajDatum(nedjelja) << ") ===\n";

    if (dostupniTreninzi.empty())
    {
        std::cout << "Nema predstojećih grupnih treninga u tekućoj sedmici.\n";
        return dostupniTreninzi;
    }

    for (const GrupniTrening& trening : dostupniTreninzi)
    {
        long danIndeks =
            vrijeme::razlikaUDanima(pocetakTekuceSedmice(sada), trening.getDatumIVrijemePocetka()) % 7;
        unsigned int zauzeto = brojPrijavljenih[trening.getId()] + brojPonudjenih[trening.getId()];
        unsigned int slobodnihMjesta = (zauzeto >= trening.getMaxUcesnika())
            ? 0
            : (trening.getMaxUcesnika() - zauzeto);

        auto itTrener = imenaTrenera.find(trening.getKorisnickoImeTrenera());
        std::string prikazTrenera = (itTrener != imenaTrenera.end())
            ? itTrener->second
            : trening.getKorisnickoImeTrenera();

        std::cout << "[ID: " << trening.getId() << "] "
                  << nazivDanaUSedmici(danIndeks) << ", "
                  << vrijeme::formatirajVrijeme(trening.getDatumIVrijemePocetka())
                  << " (" << trening.getTrajanjeMinuti() << " min) | "
                  << "Tip: " << trening.getTipTreninga()
                  << " | Trener: " << prikazTrenera
                  << " | Slobodnih mjesta: " << slobodnihMjesta << "/" << trening.getMaxUcesnika();

        std::size_t naCekanju = brojNaCekanju[trening.getId()];
        if (naCekanju > 0)
        {
            std::cout << " (lista čekanja: " << naCekanju << ")";
        }
        std::cout << "\n";
    }

    return dostupniTreninzi;
}

bool UpravljanjePrijavamaGrupnih::prijaviClanaNaTrening(
    int clanId,
    int treningId,
    std::string& poruka,
    const std::filesystem::path& putanjaTreninzi,
    const std::filesystem::path& putanjaPrijave,
    const std::filesystem::path& putanjaListaCekanja,
    const std::filesystem::path& putanjaClanarine,
    const std::filesystem::path& putanjaZabrane)
{
    if (clanId <= 0 || treningId <= 0)
    {
        poruka = "Neispravan ID člana ili treninga.";
        return false;
    }

    std::time_t sada = vrijeme::trenutnoVrijeme();

    if (!provjeriClanarinuZaGrupne(clanId, sada, putanjaClanarine, poruka))
    {
        return false;
    }

    if (!provjeriAktivnuZabranu(clanId, sada, putanjaZabrane, poruka))
    {
        return false;
    }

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

    if (izabraniTrening->getStatus() != "zakazan" || izabraniTrening->getDatumIVrijemePocetka() <= sada)
    {
        poruka = "Prijava odbijena: izabrani trening više nije dostupan za prijavu.";
        return false;
    }

    bool upisanNaTrening = false;
    bool trebaNaListuCekanja = false;
    bool duplaPrijava = false;
    unsigned int slobodnihPoslijePrijave = 0;

    SkladisteFajlova::izmijeniRedove(putanjaPrijave, [&](std::vector<std::string>& redovi)
    {
        int najveciId = 0;
        unsigned int brojPrijavljenih = 0;

        for (const std::string& red : redovi)
        {
            PrijavaGrupnog p = PrijavaGrupnog::izReda(red);
            if (p.getId() > najveciId)
            {
                najveciId = p.getId();
            }
            if (p.getTreningId() == treningId && p.getStatus() == "prijavljen")
            {
                if (p.getClanId() == clanId)
                {
                    duplaPrijava = true;
                    poruka = "Prijava odbijena: već ste prijavljeni na ovaj grupni trening.";
                    return;
                }
                ++brojPrijavljenih;
            }
        }

        std::vector<ListaCekanja> listaCekanja = ucitajListuCekanja(putanjaListaCekanja);
        std::size_t brojCeka = 0;
        unsigned int brojPonudjenih = 0;
        for (const ListaCekanja& zapis : listaCekanja)
        {
            if (zapis.getTreningId() == treningId &&
                (zapis.getStatus() == "ceka" || zapis.getStatus() == "ponudjeno"))
            {
                if (zapis.getClanId() == clanId)
                {
                    duplaPrijava = true;
                    poruka = "Prijava odbijena: već se nalazite na listi čekanja za ovaj grupni trening.";
                    return;
                }
                if (zapis.getStatus() == "ceka")
                {
                    ++brojCeka;
                }
                else
                {
                    ++brojPonudjenih;
                }
            }
        }

        if (brojCeka == 0 &&
            brojPrijavljenih + brojPonudjenih < izabraniTrening->getMaxUcesnika())
        {
            PrijavaGrupnog novaPrijava(najveciId + 1, treningId, clanId, sada, "prijavljen");
            redovi.push_back(novaPrijava.uRed());
            upisanNaTrening = true;
            slobodnihPoslijePrijave =
                izabraniTrening->getMaxUcesnika() - (brojPrijavljenih + brojPonudjenih + 1);
        }
        else
        {
            trebaNaListuCekanja = true;
        }
    });

    if (duplaPrijava)
    {
        return false;
    }

    if (upisanNaTrening)
    {
        poruka = "Uspješno ste prijavljeni na grupni trening '" + izabraniTrening->getTipTreninga() +
                 "' (" + vrijeme::formatirajVrijeme(izabraniTrening->getDatumIVrijemePocetka()) +
                 "). Preostalo slobodnih mjesta: " + std::to_string(slobodnihPoslijePrijave) + ".";
        return true;
    }

    if (!trebaNaListuCekanja)
    {
        poruka = "Greška pri obradi prijave.";
        return false;
    }

    std::size_t pozicijaNaListi = 0;
    bool dodatNaListu = false;

    SkladisteFajlova::izmijeniRedove(putanjaListaCekanja, [&](std::vector<std::string>& redovi)
    {
        std::size_t aktivnih = 0;
        for (const std::string& red : redovi)
        {
            ListaCekanja zapis = ListaCekanja::izReda(red);
            if (zapis.getTreningId() == treningId &&
                (zapis.getStatus() == "ceka" || zapis.getStatus() == "ponudjeno"))
            {
                if (zapis.getClanId() == clanId)
                {
                    duplaPrijava = true;
                    poruka = "Prijava odbijena: već se nalazite na listi čekanja za ovaj grupni trening.";
                    return;
                }
                ++aktivnih;
            }
        }

        ListaCekanja noviZapis(treningId, clanId, sada, "ceka", 0);
        redovi.push_back(noviZapis.uRed());
        pozicijaNaListi = aktivnih + 1;
        dodatNaListu = true;
    });

    if (duplaPrijava)
    {
        return false;
    }

    if (dodatNaListu)
    {
        poruka = "Trening '" + izabraniTrening->getTipTreninga() +
                 "' trenutno nema slobodnih mjesta. Dodati ste na listu čekanja (pozicija: " +
                 std::to_string(pozicijaNaListi) + ").";
        return true;
    }

    poruka = "Greška pri dodavanju na listu čekanja.";
    return false;
}

bool UpravljanjePrijavamaGrupnih::oslobodiMjestoZaListuCekanja(
    int treningId,
    const std::filesystem::path& putanjaTreninzi,
    const std::filesystem::path& putanjaPrijave,
    const std::filesystem::path& putanjaListaCekanja,
    const std::filesystem::path& putanjaObavjestenja,
    const std::filesystem::path& putanjaConfig,
    std::optional<std::time_t> referentnoVrijeme)
{
    if (treningId <= 0)
    {
        return false;
    }

    std::time_t sada = referentnoVrijeme.has_value()
        ? referentnoVrijeme.value()
        : vrijeme::trenutnoVrijeme();
    std::optional<GrupniTrening> trening = pronadjiTreningPoId(treningId, putanjaTreninzi);
    if (!trening.has_value() ||
        trening->getStatus() != "zakazan" ||
        trening->getDatumIVrijemePocetka() <= sada)
    {
        return false;
    }

    Konfiguracija konfiguracija;
    if (!konfiguracija.ucitaj(putanjaConfig.string()))
    {
        throw std::runtime_error("Greška pri učitavanju konfiguracije za listu čekanja.");
    }

    unsigned int brojPrijavljenih = 0;
    for (const PrijavaGrupnog& prijava : ucitajPrijave(putanjaPrijave))
    {
        if (prijava.getTreningId() == treningId && prijava.getStatus() == "prijavljen")
        {
            ++brojPrijavljenih;
        }
    }

    int ponudjeniClanId = 0;
    std::time_t rokPotvrde = 0;

    SkladisteFajlova::izmijeniRedove(putanjaListaCekanja, [&](std::vector<std::string>& redovi)
    {
        std::vector<ListaCekanja> zapisi;
        zapisi.reserve(redovi.size());

        unsigned int brojPonudjenih = 0;
        std::optional<std::size_t> indeksPrvog = std::nullopt;

        for (std::size_t i = 0; i < redovi.size(); ++i)
        {
            ListaCekanja zapis = ListaCekanja::izReda(redovi[i]);
            zapisi.push_back(zapis);

            if (zapis.getTreningId() != treningId)
            {
                continue;
            }

            if (zapis.getStatus() == "ponudjeno")
            {
                ++brojPonudjenih;
            }
            else if (zapis.getStatus() == "ceka")
            {
                if (!indeksPrvog.has_value() ||
                    zapis.getVrijemeDodavanja() < zapisi[*indeksPrvog].getVrijemeDodavanja())
                {
                    indeksPrvog = i;
                }
            }
        }

        if (brojPrijavljenih + brojPonudjenih >= trening->getMaxUcesnika())
        {
            return;
        }

        if (!indeksPrvog.has_value())
        {
            return;
        }

        rokPotvrde = sada + static_cast<std::time_t>(konfiguracija.getRokPotvrdeMinuti()) * 60;
        if (rokPotvrde > trening->getDatumIVrijemePocetka())
        {
            rokPotvrde = trening->getDatumIVrijemePocetka();
        }

        ListaCekanja& prvi = zapisi[*indeksPrvog];
        prvi.setStatus("ponudjeno");
        prvi.setRokPotvrde(rokPotvrde);
        redovi[*indeksPrvog] = prvi.uRed();
        ponudjeniClanId = prvi.getClanId();
    });

    if (ponudjeniClanId > 0)
    {
        std::string porukaObavjestenja =
            "Oslobođeno je mjesto za grupni trening '" + trening->getTipTreninga() +
            "' (" + vrijeme::formatirajVrijeme(trening->getDatumIVrijemePocetka()) +
            ", ID: " + std::to_string(treningId) +
            "). Potvrdite dolazak najkasnije do " + vrijeme::formatirajVrijeme(rokPotvrde) + ".";

        Obavjestenje::posaljiObavjestenje(
            std::to_string(ponudjeniClanId),
            "clan",
            porukaObavjestenja,
            sada,
            putanjaObavjestenja);
        return true;
    }

    return false;
}

bool UpravljanjePrijavamaGrupnih::odjaviClanaSaTreninga(
    int clanId,
    int treningId,
    std::string& poruka,
    const std::filesystem::path& putanjaTreninzi,
    const std::filesystem::path& putanjaPrijave,
    const std::filesystem::path& putanjaListaCekanja,
    const std::filesystem::path& putanjaObavjestenja,
    const std::filesystem::path& putanjaConfig)
{
    if (clanId <= 0 || treningId <= 0)
    {
        poruka = "Neispravan ID člana ili treninga.";
        return false;
    }

    std::time_t sada = vrijeme::trenutnoVrijeme();
    std::optional<GrupniTrening> trening = pronadjiTreningPoId(treningId, putanjaTreninzi);
    if (!trening.has_value())
    {
        poruka = "Greška: grupni trening sa izabranim ID-om nije pronađen.";
        return false;
    }

    if (trening->getStatus() != "zakazan")
    {
        poruka = "Odjava nije moguća: izabrani grupni trening nije aktivan.";
        return false;
    }

    long long preostaloSekundi =
        static_cast<long long>(trening->getDatumIVrijemePocetka()) - static_cast<long long>(sada);
    if (preostaloSekundi <= 0)
    {
        poruka = "Odjava nije moguća: grupni trening je već počeo ili je završen.";
        return false;
    }

    if (preostaloSekundi < DVA_SATA_SEKUNDI)
    {
        poruka = "Odjava nije moguća: odjava sa grupnog treninga dozvoljena je najkasnije 2 sata prije početka.";
        return false;
    }

    bool odjavljen = false;
    SkladisteFajlova::izmijeniRedove(putanjaPrijave, [&](std::vector<std::string>& redovi)
    {
        for (std::string& red : redovi)
        {
            PrijavaGrupnog prijava = PrijavaGrupnog::izReda(red);
            if (prijava.getTreningId() == treningId &&
                prijava.getClanId() == clanId &&
                prijava.getStatus() == "prijavljen")
            {
                prijava.setStatus("odjavljen");
                red = prijava.uRed();
                odjavljen = true;
                break;
            }
        }
    });

    if (!odjavljen)
    {
        poruka = "Greška: nemate aktivnu prijavu na izabrani grupni trening.";
        return false;
    }

    bool ponudjenoSljedecem = oslobodiMjestoZaListuCekanja(
        treningId,
        putanjaTreninzi,
        putanjaPrijave,
        putanjaListaCekanja,
        putanjaObavjestenja,
        putanjaConfig);

    if (ponudjenoSljedecem)
    {
        poruka = "Uspješno ste se odjavili sa grupnog treninga. "
                 "Oslobođeno mjesto je ponuđeno prvom članu sa liste čekanja.";
    }
    else
    {
        poruka = "Uspješno ste se odjavili sa grupnog treninga. "
                 "Oslobođeno mjesto je vraćeno u slobodnu ponudu.";
    }
    return true;
}

bool UpravljanjePrijavamaGrupnih::potvrdiPonudjenoMjesto(
    int clanId,
    int treningId,
    std::string& poruka,
    const std::filesystem::path& putanjaTreninzi,
    const std::filesystem::path& putanjaPrijave,
    const std::filesystem::path& putanjaListaCekanja,
    const std::filesystem::path& putanjaObavjestenja,
    const std::filesystem::path& putanjaConfig,
    const std::filesystem::path& putanjaClanarine,
    const std::filesystem::path& putanjaZabrane)
    {
    if (clanId <= 0 || treningId <= 0)
    {
        poruka = "Neispravan ID člana ili treninga.";
        return false;
    }

    std::time_t sada = vrijeme::trenutnoVrijeme();
    std::optional<GrupniTrening> trening = pronadjiTreningPoId(treningId, putanjaTreninzi);
    bool treningAktivan = trening.has_value() &&
                          trening->getStatus() == "zakazan" &&
                          trening->getDatumIVrijemePocetka() > sada;
    // članarina je mogla isteći ili biti zamrznuta dok je član čekao mjesto
    std::string razlogOdbijanja;
    bool imaPravo = provjeriClanarinuZaGrupne(clanId, sada, putanjaClanarine, razlogOdbijanja) && provjeriAktivnuZabranu(clanId, sada, putanjaZabrane, razlogOdbijanja);

    bool pronadjenaPonuda = false;
    bool isteklaPonuda = false;
    bool prihvacenaPonuda = false;

    // oba fajla se mijenjaju dok su prijave zaključane, da mjesto u međuvremenu ne bi dobio neko drugi
    SkladisteFajlova::izmijeniRedove(putanjaPrijave, [&](std::vector<std::string>& redovi)
    {
        SkladisteFajlova::izmijeniRedove(putanjaListaCekanja, [&](std::vector<std::string>& redoviListe)
        {
            for (std::string& red : redoviListe)
            {
                ListaCekanja zapis = ListaCekanja::izReda(red);
                if (zapis.getTreningId() == treningId &&
                    zapis.getClanId() == clanId &&
                    zapis.getStatus() == "ponudjeno")
                {
                    pronadjenaPonuda = true;
                    if (!treningAktivan || !imaPravo || sada > zapis.getRokPotvrde())
                    {
                        zapis.setStatus("isteklo");
                        red = zapis.uRed();
                        isteklaPonuda = true;
                    }
                    else
                    {
                        zapis.setStatus("prihvaceno");
                        red = zapis.uRed();
                        prihvacenaPonuda = true;
                    }
                    break;
                }
            }
        });

        if (!prihvacenaPonuda)
        {
            return;
        }

        int najveciId = 0;
        for (const std::string& red : redovi)
        {
            PrijavaGrupnog postojeca = PrijavaGrupnog::izReda(red);
            if (postojeca.getId() > najveciId)
            {
                najveciId = postojeca.getId();
            }
            if (postojeca.getTreningId() == treningId &&
                postojeca.getClanId() == clanId &&
                postojeca.getStatus() == "prijavljen")
            {
                return;
            }
        }

        PrijavaGrupnog novaPrijava(najveciId + 1, treningId, clanId, sada, "prijavljen");
        redovi.push_back(novaPrijava.uRed());
    });

    if (!pronadjenaPonuda)
    {
        poruka = "Nemate aktivnu ponudu za izabrani grupni trening.";
        return false;
    }

    if (isteklaPonuda)
    {
        if (treningAktivan)
        {
            oslobodiMjestoZaListuCekanja(
                treningId,
                putanjaTreninzi,
                putanjaPrijave,
                putanjaListaCekanja,
                putanjaObavjestenja,
                putanjaConfig);
        }
        poruka = imaPravo ? "Potvrda nije moguća: rok za potvrdu ponuđenog mjesta je istekao." : razlogOdbijanja;
        return false;
    }

    if (!prihvacenaPonuda)
    {
        poruka = "Greška pri potvrdi ponuđenog mjesta.";
        return false;
    }


    poruka = "Uspješno ste potvrdili dolazak i prijavljeni ste na grupni trening '" +
             trening->getTipTreninga() + "' (" +
             vrijeme::formatirajVrijeme(trening->getDatumIVrijemePocetka()) + ").";
    return true;
}

bool UpravljanjePrijavamaGrupnih::odbijPonudjenoMjesto(
    int clanId,
    int treningId,
    std::string& poruka,
    const std::filesystem::path& putanjaTreninzi,
    const std::filesystem::path& putanjaPrijave,
    const std::filesystem::path& putanjaListaCekanja,
    const std::filesystem::path& putanjaObavjestenja,
    const std::filesystem::path& putanjaConfig)
{
    if (clanId <= 0 || treningId <= 0)
    {
        poruka = "Neispravan ID člana ili treninga.";
        return false;
    }

    bool uklonjenaPonuda = false;
    SkladisteFajlova::izmijeniRedove(putanjaListaCekanja, [&](std::vector<std::string>& redovi)
    {
        for (auto it = redovi.begin(); it != redovi.end(); ++it)
        {
            ListaCekanja zapis = ListaCekanja::izReda(*it);
            if (zapis.getTreningId() == treningId &&
                zapis.getClanId() == clanId &&
                zapis.getStatus() == "ponudjeno")
            {
                redovi.erase(it);
                uklonjenaPonuda = true;
                break;
            }
        }
    });

    if (!uklonjenaPonuda)
    {
        poruka = "Nemate aktivnu ponudu za izabrani grupni trening.";
        return false;
    }

    bool ponudjenoSljedecem = oslobodiMjestoZaListuCekanja(
        treningId,
        putanjaTreninzi,
        putanjaPrijave,
        putanjaListaCekanja,
        putanjaObavjestenja,
        putanjaConfig);

    if (ponudjenoSljedecem)
    {
        poruka = "Ponuda je odbijena i uklonjeni ste sa liste čekanja. Mjesto je ponuđeno sljedećem članu.";
    }
    else
    {
        poruka = "Ponuda je odbijena i uklonjeni ste sa liste čekanja.";
    }
    return true;
}

bool UpravljanjePrijavamaGrupnih::odjaviSaListeCekanja(
    int clanId,
    int treningId,
    std::string& poruka,
    const std::filesystem::path& putanjaTreninzi,
    const std::filesystem::path& putanjaPrijave,
    const std::filesystem::path& putanjaListaCekanja,
    const std::filesystem::path& putanjaObavjestenja,
    const std::filesystem::path& putanjaConfig)
{
    if (clanId <= 0 || treningId <= 0)
    {
        poruka = "Neispravan ID člana ili treninga.";
        return false;
    }

    bool uklonjen = false;
    bool bilaPonuda = false;

    SkladisteFajlova::izmijeniRedove(putanjaListaCekanja, [&](std::vector<std::string>& redovi)
    {
        for (auto it = redovi.begin(); it != redovi.end(); ++it)
        {
            ListaCekanja zapis = ListaCekanja::izReda(*it);
            if (zapis.getTreningId() == treningId &&
                zapis.getClanId() == clanId &&
                (zapis.getStatus() == "ceka" || zapis.getStatus() == "ponudjeno"))
            {
                bilaPonuda = (zapis.getStatus() == "ponudjeno");
                redovi.erase(it);
                uklonjen = true;
                break;
            }
        }
    });

    if (!uklonjen)
    {
        poruka = "Greška: ne nalazite se na listi čekanja za izabrani grupni trening.";
        return false;
    }

    if (bilaPonuda)
    {
        oslobodiMjestoZaListuCekanja(
            treningId,
            putanjaTreninzi,
            putanjaPrijave,
            putanjaListaCekanja,
            putanjaObavjestenja,
            putanjaConfig);
    }

    poruka = "Uspješno ste se odjavili sa liste čekanja.";
    return true;
}

void UpravljanjePrijavamaGrupnih::obradiIstekPonuda(
    std::time_t sada,
    const std::filesystem::path& putanjaTreninzi,
    const std::filesystem::path& putanjaPrijave,
    const std::filesystem::path& putanjaListaCekanja,
    const std::filesystem::path& putanjaObavjestenja,
    const std::filesystem::path& putanjaConfig)
{
    std::vector<ListaCekanja> pocetnaLista = ucitajListuCekanja(putanjaListaCekanja);
    bool imaPonudjenih = false;
    for (const ListaCekanja& zapis : pocetnaLista)
    {
        if (zapis.getStatus() == "ponudjeno")
        {
            imaPonudjenih = true;
            break;
        }
    }

    if (!imaPonudjenih)
    {
        return;
    }

    std::unordered_map<int, GrupniTrening> mapaTreninga = napraviMapuTreninga(putanjaTreninzi);
    bool imaIsteklih = false;
    for (const ListaCekanja& zapis : pocetnaLista)
    {
        bool treningAktivan = false;
        if (zapis.getStatus() == "ponudjeno" &&
            jePonudaIstekla(zapis, mapaTreninga, sada, treningAktivan))
        {
            imaIsteklih = true;
            break;
        }
    }

    if (!imaIsteklih)
    {
        return;
    }

    std::unordered_map<int, std::size_t> oslobodjeniPoTreningu;
    SkladisteFajlova::izmijeniRedove(putanjaListaCekanja, [&](std::vector<std::string>& redovi)
    {
        for (std::string& red : redovi)
        {
            ListaCekanja zapis = ListaCekanja::izReda(red);
            if (zapis.getStatus() != "ponudjeno")
            {
                continue;
            }

            bool treningAktivan = false;
            if (jePonudaIstekla(zapis, mapaTreninga, sada, treningAktivan))
            {
                zapis.setStatus("isteklo");
                red = zapis.uRed();
                if (treningAktivan)
                {
                    ++oslobodjeniPoTreningu[zapis.getTreningId()];
                }
            }
        }
    });

    for (const auto& par : oslobodjeniPoTreningu)
    {
        for (std::size_t i = 0; i < par.second; ++i)
        {
            if (!oslobodiMjestoZaListuCekanja(
                    par.first,
                    putanjaTreninzi,
                    putanjaPrijave,
                    putanjaListaCekanja,
                    putanjaObavjestenja,
                    putanjaConfig,
                    sada))
            {
                break;
            }
        }
    }
}

void UpravljanjePrijavamaGrupnih::prikaziMeniClana(
    const KorisnickiNalog& prijavljeniNalog,
    const std::filesystem::path& putanjaClanovi,
    const std::filesystem::path& putanjaTreninzi,
    const std::filesystem::path& putanjaPrijave,
    const std::filesystem::path& putanjaListaCekanja,
    const std::filesystem::path& putanjaClanarine,
    const std::filesystem::path& putanjaZabrane,
    const std::filesystem::path& putanjaZaposleni,
    const std::filesystem::path& putanjaObavjestenja,
    const std::filesystem::path& putanjaConfig)
{
    std::optional<Clan> clan = pronadjiClanaPoKorisnickomImenu(
        prijavljeniNalog.getKorisnickoIme(), putanjaClanovi);
    if (!clan.has_value())
    {
        std::cout << "Greška: podaci člana nisu pronađeni u evidenciji.\n";
        unos::pauziraj();
        unos::ocistiEkran();
        return;
    }

    while (true)
    {
        int izbor = unos::prikaziMeni(
            "Grupni treninzi",
            {
                "Pregled sedmičnog rasporeda i prijava na trening", "Moji prijavljeni treninzi i lista čekanja",
                "Otkazani treninzi"
            },
            "Povratak");

        if (izbor == 0)
        {
            break;
        }

        dogadjaji::obradiVremenskeDogadjaje();
        if (izbor == 1)
        {
            std::vector<GrupniTrening> raspored = prikaziSedmicniRasporedZaClana(
                putanjaTreninzi, putanjaPrijave, putanjaListaCekanja, putanjaZaposleni);

            if (!raspored.empty())
            {
                int treningId = unos::unesiCijeliBroj(
                    "Unesite ID treninga za prijavu (0 za povratak): ",
                    0,
                    1000000);

                if (treningId == 0)
                {
                    unos::ocistiEkran();
                    continue;
                }

                bool postojiURasporedu = false;
                for (const GrupniTrening& t : raspored)
                {
                    if (t.getId() == treningId)
                    {
                        postojiURasporedu = true;
                        break;
                    }
                }

                if (!postojiURasporedu)
                {
                    std::cout << "Greška: trening sa ID-om " << treningId
                              << " nije dostupan u sedmičnom rasporedu.\n";
                }
                else
                {
                    int potvrda = unos::prikaziMeni(
                        "Potvrda prijave na trening ID " + std::to_string(treningId),
                        {"Potvrdi prijavu"},
                        "Odustani");
                    if (potvrda == 1)
                    {
                        std::string poruka;
                        prijaviClanaNaTrening(
                            clan->getId(),
                            treningId,
                            poruka,
                            putanjaTreninzi,
                            putanjaPrijave,
                            putanjaListaCekanja,
                            putanjaClanarine,
                            putanjaZabrane);
                        std::cout << poruka << "\n";
                    }
                    else
                    {
                        std::cout << "Prijava je otkazana.\n";
                    }
                }
            }
        }
        else if (izbor == 2)
        {
            bool prvaIteracija = true;
            while (true)
            {
                dogadjaji::obradiVremenskeDogadjaje();

                std::vector<GrupniTrening> mojiPrijavljeni;
                std::vector<StavkaListeCekanjaClana> mojaListaCekanja;
                prikaziMojeTreningeIListuCekanja(
                    clan->getId(),
                    putanjaTreninzi,
                    putanjaPrijave,
                    putanjaListaCekanja,
                    putanjaZaposleni,
                    mojiPrijavljeni,
                    mojaListaCekanja);

                if (mojiPrijavljeni.empty() && mojaListaCekanja.empty())
                {
                    if (prvaIteracija)
                    {
                        unos::pauziraj();
                        unos::ocistiEkran();
                    }
                    break;
                }
                prvaIteracija = false;

                int akcija = unos::prikaziMeni(
                    "Opcije za moje treninge i listu čekanja",
                    {
                        "Odjava sa prijavljenog treninga",
                        "Potvrda ponuđenog mjesta sa liste čekanja",
                        "Odbijanje ponuđenog mjesta sa liste čekanja",
                        "Odjava sa liste čekanja"
                    },
                    "Povratak");

                if (akcija == 0)
                {
                    break;
                }

                dogadjaji::obradiVremenskeDogadjaje();
                prikaziMojeTreningeIListuCekanja(
                    clan->getId(),
                    putanjaTreninzi,
                    putanjaPrijave,
                    putanjaListaCekanja,
                    putanjaZaposleni,
                    mojiPrijavljeni,
                    mojaListaCekanja);

                if (akcija == 1)
                {
                    if (mojiPrijavljeni.empty())
                    {
                        std::cout << "\nNemate prijavljenih grupnih treninga za odjavu.\n";
                    }
                    else
                    {
                        int treningId = unos::unesiCijeliBroj(
                            "\nUnesite ID treninga za odjavu (0 za povratak): ",
                            0,
                            1000000);
                        if (treningId == 0)
                        {
                            unos::ocistiEkran();
                            continue;
                        }

                        int potvrda = unos::prikaziMeni(
                            "Potvrda odjave sa treninga ID " + std::to_string(treningId),
                            {"Potvrdi odjavu"},
                            "Odustani");
                        if (potvrda == 1)
                        {
                            std::string poruka;
                            odjaviClanaSaTreninga(
                                clan->getId(),
                                treningId,
                                poruka,
                                putanjaTreninzi,
                                putanjaPrijave,
                                putanjaListaCekanja,
                                putanjaObavjestenja,
                                putanjaConfig);
                            std::cout << poruka << "\n";
                        }
                        else
                        {
                            std::cout << "Odjava je otkazana.\n";
                        }
                    }
                }
                else if (akcija == 2)
                {
                    int treningId = unos::unesiCijeliBroj(
                        "\nUnesite ID treninga za potvrdu ponuđenog mjesta (0 za povratak): ",
                        0,
                        1000000);
                    if (treningId == 0)
                    {
                        unos::ocistiEkran();
                        continue;
                    }

                    std::string poruka;
                    potvrdiPonudjenoMjesto(
                        clan->getId(),
                        treningId,
                        poruka,
                        putanjaTreninzi,
                        putanjaPrijave,
                        putanjaListaCekanja,
                        putanjaObavjestenja,
                        putanjaConfig);
                    std::cout << poruka << "\n";
                }
                else if (akcija == 3)
                {
                    int treningId = unos::unesiCijeliBroj(
                        "\nUnesite ID treninga za odbijanje ponude (0 za povratak): ",
                        0,
                        1000000);
                    if (treningId == 0)
                    {
                        unos::ocistiEkran();
                        continue;
                    }

                    int potvrda = unos::prikaziMeni(
                        "Potvrda odbijanja ponude za trening ID " + std::to_string(treningId),
                        {"Potvrdi odbijanje"},
                        "Odustani");
                    if (potvrda == 1)
                    {
                        std::string poruka;
                        odbijPonudjenoMjesto(
                            clan->getId(),
                            treningId,
                            poruka,
                            putanjaTreninzi,
                            putanjaPrijave,
                            putanjaListaCekanja,
                            putanjaObavjestenja,
                            putanjaConfig);
                        std::cout << poruka << "\n";
                    }
                    else
                    {
                        std::cout << "Odbijanje ponude je otkazano.\n";
                    }
                }
                else if (akcija == 4)
                {
                    if (mojaListaCekanja.empty())
                    {
                        std::cout << "\nNiste ni na jednoj listi čekanja.\n";
                    }
                    else
                    {
                        int treningId = unos::unesiCijeliBroj(
                            "\nUnesite ID treninga za odjavu sa liste čekanja (0 za povratak): ",
                            0,
                            1000000);
                        if (treningId == 0)
                        {
                            unos::ocistiEkran();
                            continue;
                        }

                        int potvrda = unos::prikaziMeni(
                            "Potvrda odjave sa liste čekanja za trening ID " + std::to_string(treningId),
                            {"Potvrdi odjavu"},
                            "Odustani");
                        if (potvrda == 1)
                        {
                            std::string poruka;
                            odjaviSaListeCekanja(
                                clan->getId(),
                                treningId,
                                poruka,
                                putanjaTreninzi,
                                putanjaPrijave,
                                putanjaListaCekanja,
                                putanjaObavjestenja,
                                putanjaConfig);
                            std::cout << poruka << "\n";
                        }
                        else
                        {
                            std::cout << "Odjava sa liste čekanja je otkazana.\n";
                        }
                    }
                }

                unos::pauziraj();
                unos::ocistiEkran();
            }
            continue;
        }

        else if (izbor == 3)
        {
            OtkazivanjeTreninga::prikaziOtkazane(clan->getId());
        }

        unos::pauziraj();
        unos::ocistiEkran();
    }
}
