#include "UpravljanjePrijavamaGrupnih.h"
#include "Clan.h"
#include "Clanarina.h"
#include "Dogadjaji.h"
#include "FormatPodatka.h"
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
                           vrijeme::formatirajDatum(najkasnijaZabrana) + ".";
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
    for (const ListaCekanja& zapis : svaListaCekanja)
    {
        if (zapis.getStatus() == "ceka" || zapis.getStatus() == "ponudjeno")
        {
            ++brojNaCekanju[zapis.getTreningId()];
        }
    }

    std::time_t sada = vrijeme::trenutnoVrijeme();
    std::time_t ponedjeljak = pocetakTekuceSedmice(sada);
    std::time_t nedjelja = vrijeme::dodajDane(ponedjeljak, 6);

    std::vector<GrupniTrening> dostupniTreninzi;
    for (const GrupniTrening& trening : sviTreninzi)
    {
        if (trening.getStatus() != "zakazan" || trening.getDatumIVrijemePocetka() <= sada)
        {
            continue;
        }

        long razlikaDana = vrijeme::razlikaUDanima(ponedjeljak, trening.getDatumIVrijemePocetka());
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
              << vrijeme::formatirajDatum(ponedjeljak) << " - "
              << vrijeme::formatirajDatum(nedjelja) << ") ===\n";

    if (dostupniTreninzi.empty())
    {
        std::cout << "Nema predstojećih grupnih treninga u tekućoj sedmici.\n";
        return dostupniTreninzi;
    }

    for (const GrupniTrening& trening : dostupniTreninzi)
    {
        long danIndeks = vrijeme::razlikaUDanima(ponedjeljak, trening.getDatumIVrijemePocetka());
        unsigned int prijavljeno = brojPrijavljenih[trening.getId()];
        unsigned int slobodnihMjesta = (prijavljeno >= trening.getMaxUcesnika())
            ? 0
            : (trening.getMaxUcesnika() - prijavljeno);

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
        std::size_t brojNaListiCekanja = 0;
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
                ++brojNaListiCekanja;
            }
        }

        if (brojNaListiCekanja == 0 && brojPrijavljenih < izabraniTrening->getMaxUcesnika())
        {
            PrijavaGrupnog novaPrijava(najveciId + 1, treningId, clanId, sada, "prijavljen");
            redovi.push_back(novaPrijava.uRed());
            upisanNaTrening = true;
            slobodnihPoslijePrijave = izabraniTrening->getMaxUcesnika() - (brojPrijavljenih + 1);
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

void UpravljanjePrijavamaGrupnih::prikaziMeniClana(
    const KorisnickiNalog& prijavljeniNalog,
    const std::filesystem::path& putanjaClanovi,
    const std::filesystem::path& putanjaTreninzi,
    const std::filesystem::path& putanjaPrijave,
    const std::filesystem::path& putanjaListaCekanja,
    const std::filesystem::path& putanjaClanarine,
    const std::filesystem::path& putanjaZabrane,
    const std::filesystem::path& putanjaZaposleni)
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
            {"Pregled sedmičnog rasporeda i prijava na trening"},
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

        unos::pauziraj();
        unos::ocistiEkran();
    }
}
