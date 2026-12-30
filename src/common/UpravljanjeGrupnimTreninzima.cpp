#include "UpravljanjeGrupnimTreninzima.h"
#include "Dogadjaji.h"
#include "ListaCekanja.h"
#include "Obavjestenje.h"
#include "PrijavaGrupnog.h"
#include "SkladisteFajlova.h"
#include "Unos.h"
#include "UpravljanjeDostupnoscu.h"
#include "UpravljanjeZaposlenima.h"
#include "Vrijeme.h"

#include <algorithm>
#include <cstddef>
#include <ctime>
#include <iostream>
#include <optional>
#include <stdexcept>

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

    bool terminiSePreklapaju(std::time_t pocetakA,
                             unsigned int trajanjeA,
                             std::time_t pocetakB,
                             unsigned int trajanjeB)
    {
        long long razlikaAB = vrijeme::razlikaUMinutama(pocetakA, pocetakB);
        long long razlikaBA = vrijeme::razlikaUMinutama(pocetakB, pocetakA);
        return razlikaAB < static_cast<long long>(trajanjeA) &&
               razlikaBA < static_cast<long long>(trajanjeB);
    }

    std::optional<std::string> pronadjiSpecijalizacijuTrenera(
        const std::string& korisnickoImeTrenera,
        const std::filesystem::path& putanjaZaposleni)
    {
        std::vector<Zaposleni> zaposleni = UpravljanjeZaposlenima::ucitajZaposlene(putanjaZaposleni);
        for (const Zaposleni& z : zaposleni)
        {
            if (z.getKorisnickoIme() == korisnickoImeTrenera)
            {
                return z.getSpecijalizacija();
            }
        }
        return std::nullopt;
    }

    void ispisiZakazaneTermineTrenera(const std::vector<GrupniTrening>& treninzi,
                                      const std::string& korisnickoImeTrenera)
    {
        for (const GrupniTrening& trening : treninzi)
        {
            if (trening.getKorisnickoImeTrenera() != korisnickoImeTrenera ||
                trening.getStatus() != "zakazan")
            {
                continue;
            }

            std::cout << "[ID: " << trening.getId() << "] "
                      << vrijeme::formatirajVrijeme(trening.getDatumIVrijemePocetka())
                      << " (" << trening.getTrajanjeMinuti() << " min) | "
                      << trening.getTipTreninga()
                      << " | Učesnici: " << trening.getMinUcesnika() << "-" << trening.getMaxUcesnika()
                      << "\n";
        }
    }
}

std::vector<GrupniTrening> UpravljanjeGrupnimTreninzima::ucitajTreninge(const std::filesystem::path& putanja)
{
    std::vector<std::string> redovi = SkladisteFajlova::procitajRedove(putanja);
    std::vector<GrupniTrening> treninzi;
    treninzi.reserve(redovi.size());

    for (const std::string& red : redovi)
    {
        treninzi.push_back(GrupniTrening::izReda(red));
    }

    return treninzi;
}

void UpravljanjeGrupnimTreninzima::sacuvajTreninge(const std::vector<GrupniTrening>& treninzi,
                                                  const std::filesystem::path& putanja)
{
    std::vector<std::string> redovi;
    redovi.reserve(treninzi.size());

    for (const GrupniTrening& trening : treninzi)
    {
        redovi.push_back(trening.uRed());
    }

    SkladisteFajlova::upisiRedove(putanja, redovi);
}

bool UpravljanjeGrupnimTreninzima::imaPreklapanjeSaPersonalnimTreningom(
    const std::string& korisnickoImeTrenera,
    std::time_t datumIVrijemePocetka,
    unsigned int trajanjeMinuti)
{
    std::time_t kraj = datumIVrijemePocetka + static_cast<std::time_t>(trajanjeMinuti) * 60;
    return UpravljanjeDostupnoscu::imaPreklapanjeSaZauzetimTerminom(
        korisnickoImeTrenera, datumIVrijemePocetka, kraj);
}

std::vector<std::string> UpravljanjeGrupnimTreninzima::getPrijavljeneClanove(int treningId)
{
    std::vector<std::string> clanovi;
    for (const std::string& red : SkladisteFajlova::procitajRedove("data/prijave_grupnih.txt"))
    {
        PrijavaGrupnog prijava = PrijavaGrupnog::izReda(red);
        if (prijava.getTreningId() == treningId && prijava.getStatus() == "prijavljen")
        {
            clanovi.push_back(std::to_string(prijava.getClanId()));
        }
    }
    return clanovi;
}

std::vector<std::string> UpravljanjeGrupnimTreninzima::getClanoveNaListiCekanja(int treningId)
{
    std::vector<std::string> clanovi;
    for (const std::string& red : SkladisteFajlova::procitajRedove("data/lista_cekanja.txt"))
    {
        ListaCekanja zapis = ListaCekanja::izReda(red);
        if (zapis.getTreningId() == treningId &&
            (zapis.getStatus() == "ceka" || zapis.getStatus() == "ponudjeno"))
        {
            clanovi.push_back(std::to_string(zapis.getClanId()));
        }
    }
    return clanovi;
}

bool UpravljanjeGrupnimTreninzima::validirajTermin(
    const std::string& korisnickoImeTrenera,
    const std::string& tipTreninga,
    std::time_t datumIVrijemePocetka,
    unsigned int trajanjeMinuti,
    unsigned int minUcesnika,
    unsigned int maxUcesnika,
    const std::vector<GrupniTrening>& postojeciTreninzi,
    std::string& porukaGreske,
    int ignorisaniTreningId,
    const std::filesystem::path& putanjaZaposleni)
{
    if (tipTreninga.empty())
    {
        porukaGreske = "Tip treninga ne smije biti prazan.";
        return false;
    }

    if (trajanjeMinuti == 0)
    {
        porukaGreske = "Trajanje treninga mora biti veće od 0 minuta.";
        return false;
    }

    if (minUcesnika == 0 || maxUcesnika == 0)
    {
        porukaGreske = "Minimalan i maksimalan broj učesnika moraju biti pozitivni brojevi.";
        return false;
    }

    if (minUcesnika > maxUcesnika)
    {
        porukaGreske = "Minimalan broj učesnika ne može biti veći od maksimalnog.";
        return false;
    }

    std::time_t sada = vrijeme::trenutnoVrijeme();
    if (vrijeme::razlikaUMinutama(sada, datumIVrijemePocetka) <= 180)
    {
        porukaGreske = "Do početka treninga mora ostati više od 3 sata.";
        return false;
    }

    std::optional<std::string> specijalizacija =
        pronadjiSpecijalizacijuTrenera(korisnickoImeTrenera, putanjaZaposleni);
    if (!specijalizacija.has_value() || specijalizacija->empty() || tipTreninga != *specijalizacija)
    {
        porukaGreske = "Tip treninga ne odgovara specijalizaciji trenera.";
        return false;
    }

    for (const GrupniTrening& postojeci : postojeciTreninzi)
    {
        if (postojeci.getId() == ignorisaniTreningId)
        {
            continue;
        }
        if (postojeci.getKorisnickoImeTrenera() != korisnickoImeTrenera)
        {
            continue;
        }
        if (postojeci.getStatus() != "zakazan")
        {
            continue;
        }

        if (terminiSePreklapaju(datumIVrijemePocetka,
                                trajanjeMinuti,
                                postojeci.getDatumIVrijemePocetka(),
                                postojeci.getTrajanjeMinuti()))
        {
            porukaGreske = "Termin se preklapa sa drugim zakazanim grupnim treningom ovog trenera.";
            return false;
        }
    }

    if (imaPreklapanjeSaPersonalnimTreningom(korisnickoImeTrenera, datumIVrijemePocetka, trajanjeMinuti))
    {
        porukaGreske = "Termin se preklapa sa personalnim treningom ovog trenera.";
        return false;
    }

    porukaGreske.clear();
    return true;
}

void UpravljanjeGrupnimTreninzima::dodajTermin(const std::string& korisnickoImeTrenera,
                                              const std::filesystem::path& putanja,
                                              const std::filesystem::path& putanjaZaposleni)
{
    std::cout << "=== Dodavanje termina grupnog treninga ===\n";

    std::string tipTreninga = unos::unesiTekst("Tip treninga: ");
    std::time_t datumIVrijemePocetka =
        unos::unesiDatumIVrijeme("Datum i vrijeme početka (DD.MM.GGGG. HH:MM): ");
    unsigned int trajanjeMinuti =
        static_cast<unsigned int>(unos::unesiCijeliBroj("Trajanje u minutama: ", 1, 600));
    unsigned int minUcesnika =
        static_cast<unsigned int>(unos::unesiCijeliBroj("Minimalan broj učesnika: ", 1, 1000));
    unsigned int maxUcesnika =
        static_cast<unsigned int>(unos::unesiCijeliBroj("Maksimalan broj učesnika: ", 1, 1000));

    bool dodato = false;
    int noviId = 0;
    std::string porukaGreske;

    SkladisteFajlova::izmijeniRedove(putanja, [&](std::vector<std::string>& redovi)
    {
        std::vector<GrupniTrening> postojeciTreninzi;
        postojeciTreninzi.reserve(redovi.size());

        int najveciId = 0;
        for (const std::string& red : redovi)
        {
            GrupniTrening trening = GrupniTrening::izReda(red);
            if (trening.getId() > najveciId)
            {
                najveciId = trening.getId();
            }
            postojeciTreninzi.push_back(trening);
        }

        if (!validirajTermin(korisnickoImeTrenera,
                             tipTreninga,
                             datumIVrijemePocetka,
                             trajanjeMinuti,
                             minUcesnika,
                             maxUcesnika,
                             postojeciTreninzi,
                             porukaGreske,
                             -1,
                             putanjaZaposleni))
        {
            return;
        }

        noviId = najveciId + 1;
        GrupniTrening noviTrening(noviId,
                                  tipTreninga,
                                  korisnickoImeTrenera,
                                  datumIVrijemePocetka,
                                  trajanjeMinuti,
                                  minUcesnika,
                                  maxUcesnika);
        redovi.push_back(noviTrening.uRed());
        dodato = true;
    });

    if (dodato)
    {
        std::cout << "Termin grupnog treninga je uspješno dodat (ID: " << noviId << ").\n";
    }
    else
    {
        std::cout << "Greška: " << porukaGreske << "\n";
    }
}

void UpravljanjeGrupnimTreninzima::izmijeniTermin(const std::string& korisnickoImeTrenera,
                                                  const std::filesystem::path& putanja,
                                                  const std::filesystem::path& putanjaZaposleni,
                                                  const std::filesystem::path& putanjaObavjestenja)
{
    std::vector<GrupniTrening> sviTreninzi = ucitajTreninge(putanja);
    std::vector<GrupniTrening> zakazaniTrenera;
    for (const GrupniTrening& trening : sviTreninzi)
    {
        if (trening.getKorisnickoImeTrenera() == korisnickoImeTrenera &&
            trening.getStatus() == "zakazan")
        {
            zakazaniTrenera.push_back(trening);
        }
    }

    if (zakazaniTrenera.empty())
    {
        std::cout << "Nemate zakazanih grupnih treninga za izmjenu.\n";
        return;
    }

    std::cout << "=== Zakazani grupni treninzi ===\n";
    ispisiZakazaneTermineTrenera(zakazaniTrenera, korisnickoImeTrenera);

    int id = unos::unesiCijeliBroj("Unesite ID termina za izmjenu (0 za odustajanje): ", 0, 1000000);
    if (id == 0)
    {
        return;
    }

    std::optional<GrupniTrening> izabrani = std::nullopt;
    for (const GrupniTrening& trening : zakazaniTrenera)
    {
        if (trening.getId() == id)
        {
            izabrani = trening;
            break;
        }
    }

    if (!izabrani.has_value())
    {
        std::cout << "Greška: zakazan termin sa unesenim ID-om nije pronađen.\n";
        return;
    }

    if (vrijeme::razlikaUMinutama(vrijeme::trenutnoVrijeme(), izabrani->getDatumIVrijemePocetka()) <= 180)
    {
        std::cout << "Greška: nije dozvoljena izmjena termina za koji je do početka ostalo 3 sata ili manje.\n";
        return;
    }

    int izborPolja = unos::prikaziMeni(
        "Izmjena termina ID " + std::to_string(id),
        {"Tip treninga",
         "Datum i vrijeme početka",
         "Trajanje (u minutama)",
         "Minimalan i maksimalan broj učesnika"},
        "Odustani");

    if (izborPolja == 0)
    {
        return;
    }

    std::string noviTip = izabrani->getTipTreninga();
    std::time_t noviPocetak = izabrani->getDatumIVrijemePocetka();
    unsigned int novoTrajanje = izabrani->getTrajanjeMinuti();
    unsigned int noviMin = izabrani->getMinUcesnika();
    unsigned int noviMax = izabrani->getMaxUcesnika();
    std::string opisIzmjene;

    if (izborPolja == 1)
    {
        noviTip = unos::unesiTekst("Novi tip treninga: ");
        opisIzmjene = "tip treninga promijenjen iz '" + izabrani->getTipTreninga() +
                      "' u '" + noviTip + "'";
    }
    else if (izborPolja == 2)
    {
        noviPocetak = unos::unesiDatumIVrijeme("Novi datum i vrijeme početka (DD.MM.GGGG. HH:MM): ");
        opisIzmjene = "datum i vrijeme početka promijenjeni sa " +
                      vrijeme::formatirajVrijeme(izabrani->getDatumIVrijemePocetka()) +
                      " na " + vrijeme::formatirajVrijeme(noviPocetak);
    }
    else if (izborPolja == 3)
    {
        novoTrajanje = static_cast<unsigned int>(unos::unesiCijeliBroj("Novo trajanje u minutama: ", 1, 600));
        opisIzmjene = "trajanje promijenjeno sa " +
                      std::to_string(izabrani->getTrajanjeMinuti()) + " min na " +
                      std::to_string(novoTrajanje) + " min";
    }
    else if (izborPolja == 4)
    {
        noviMin = static_cast<unsigned int>(unos::unesiCijeliBroj("Novi minimalan broj učesnika: ", 1, 1000));
        noviMax = static_cast<unsigned int>(unos::unesiCijeliBroj("Novi maksimalan broj učesnika: ", 1, 1000));
        opisIzmjene = "broj učesnika promijenjen sa " +
                      std::to_string(izabrani->getMinUcesnika()) + "-" +
                      std::to_string(izabrani->getMaxUcesnika()) + " na " +
                      std::to_string(noviMin) + "-" + std::to_string(noviMax);
    }

    if (noviTip == izabrani->getTipTreninga() &&
        noviPocetak == izabrani->getDatumIVrijemePocetka() &&
        novoTrajanje == izabrani->getTrajanjeMinuti() &&
        noviMin == izabrani->getMinUcesnika() &&
        noviMax == izabrani->getMaxUcesnika())
    {
        std::cout << "Nije napravljena nijedna izmjena.\n";
        return;
    }

    bool izmijenjeno = false;
    std::string porukaGreske;
    std::vector<std::string> prijavljeniClanovi;
    std::string stariTip = izabrani->getTipTreninga();

    SkladisteFajlova::izmijeniRedove(putanja, [&](std::vector<std::string>& redovi)
    {
        std::vector<GrupniTrening> postojeciTreninzi;
        postojeciTreninzi.reserve(redovi.size());

        std::optional<std::size_t> indeksCilja = std::nullopt;
        for (std::size_t i = 0; i < redovi.size(); ++i)
        {
            GrupniTrening trening = GrupniTrening::izReda(redovi[i]);
            if (trening.getId() == id)
            {
                indeksCilja = i;
            }
            postojeciTreninzi.push_back(trening);
        }

        if (!indeksCilja.has_value())
        {
            porukaGreske = "Termin sa unesenim ID-om više ne postoji.";
            return;
        }

        GrupniTrening& cilj = postojeciTreninzi[*indeksCilja];
        if (cilj.getKorisnickoImeTrenera() != korisnickoImeTrenera || cilj.getStatus() != "zakazan")
        {
            porukaGreske = "Termin više nije dostupan za izmjenu.";
            return;
        }

        if (vrijeme::razlikaUMinutama(vrijeme::trenutnoVrijeme(), cilj.getDatumIVrijemePocetka()) <= 180)
        {
            porukaGreske = "Nije dozvoljena izmjena termina za koji je do početka ostalo 3 sata ili manje.";
            return;
        }

        prijavljeniClanovi = getPrijavljeneClanove(id);
        if (static_cast<std::size_t>(noviMax) < prijavljeniClanovi.size())
        {
            porukaGreske = "Maksimalan broj učesnika ne može biti manji od broja trenutno prijavljenih (" +
                           std::to_string(prijavljeniClanovi.size()) +
                           "). Ako želite manji broj učesnika, morate ukloniti termin i kreirati novi.";
            return;
        }

        if (!validirajTermin(korisnickoImeTrenera,
                             noviTip,
                             noviPocetak,
                             novoTrajanje,
                             noviMin,
                             noviMax,
                             postojeciTreninzi,
                             porukaGreske,
                             id,
                             putanjaZaposleni))
        {
            return;
        }

        stariTip = cilj.getTipTreninga();
        cilj.setTipTreninga(noviTip);
        cilj.setDatumIVrijemePocetka(noviPocetak);
        cilj.setTrajanjeMinuti(novoTrajanje);
        cilj.setBrojUcesnika(noviMin, noviMax);
        redovi[*indeksCilja] = cilj.uRed();
        izmijenjeno = true;
    });

    if (izmijenjeno)
    {
        std::time_t vrijemeSlanja = vrijeme::trenutnoVrijeme();
        std::string porukaObavjestenja = "Izmijenjen je grupni trening '" + stariTip +
                                         "' (ID: " + std::to_string(id) + "): " + opisIzmjene + ".";
        for (const std::string& clanId : prijavljeniClanovi)
        {
            Obavjestenje::posaljiObavjestenje(clanId, "clan", porukaObavjestenja, vrijemeSlanja, putanjaObavjestenja);
        }

        std::cout << "Termin grupnog treninga (ID: " << id << ") je uspješno izmijenjen.\n";
    }
    else
    {
        std::cout << "Greška: " << porukaGreske << "\n";
    }
}

void UpravljanjeGrupnimTreninzima::ukloniTermin(const std::string& korisnickoImeTrenera,
                                                const std::filesystem::path& putanja,
                                                const std::filesystem::path& putanjaObavjestenja)
{
    std::vector<GrupniTrening> sviTreninzi = ucitajTreninge(putanja);
    std::vector<GrupniTrening> zakazaniTrenera;
    for (const GrupniTrening& trening : sviTreninzi)
    {
        if (trening.getKorisnickoImeTrenera() == korisnickoImeTrenera &&
            trening.getStatus() == "zakazan")
        {
            zakazaniTrenera.push_back(trening);
        }
    }

    if (zakazaniTrenera.empty())
    {
        std::cout << "Nemate zakazanih grupnih treninga za uklanjanje.\n";
        return;
    }

    std::cout << "=== Zakazani grupni treninzi ===\n";
    ispisiZakazaneTermineTrenera(zakazaniTrenera, korisnickoImeTrenera);

    int id = unos::unesiCijeliBroj("Unesite ID termina za uklanjanje (0 za odustajanje): ", 0, 1000000);
    if (id == 0)
    {
        return;
    }

    std::optional<GrupniTrening> izabrani = std::nullopt;
    for (const GrupniTrening& trening : zakazaniTrenera)
    {
        if (trening.getId() == id)
        {
            izabrani = trening;
            break;
        }
    }

    if (!izabrani.has_value())
    {
        std::cout << "Greška: zakazan termin sa unesenim ID-om nije pronađen.\n";
        return;
    }

    if (vrijeme::razlikaUMinutama(vrijeme::trenutnoVrijeme(), izabrani->getDatumIVrijemePocetka()) <= 180)
    {
        std::cout << "Greška: nije dozvoljeno uklanjanje termina za koji je do početka ostalo 3 sata ili manje.\n";
        return;
    }

    int potvrda = unos::unesiCijeliBroj(
        "Da li ste sigurni da želite ukloniti termin ID " + std::to_string(id) + "? (1 - da, 0 - ne): ",
        0,
        1);
    if (potvrda == 0)
    {
        std::cout << "Uklanjanje termina je otkazano.\n";
        return;
    }

    bool uklonjeno = false;
    std::string porukaGreske;
    std::vector<std::string> prijavljeniClanovi;
    std::vector<std::string> listaCekanja;
    std::string tipTreninga = izabrani->getTipTreninga();
    std::time_t pocetak = izabrani->getDatumIVrijemePocetka();

    SkladisteFajlova::izmijeniRedove(putanja, [&](std::vector<std::string>& redovi)
    {
        std::optional<std::size_t> indeksCilja = std::nullopt;
        std::optional<GrupniTrening> cilj = std::nullopt;

        for (std::size_t i = 0; i < redovi.size(); ++i)
        {
            GrupniTrening trening = GrupniTrening::izReda(redovi[i]);
            if (trening.getId() == id)
            {
                indeksCilja = i;
                cilj = trening;
                break;
            }
        }

        if (!indeksCilja.has_value() || !cilj.has_value())
        {
            porukaGreske = "Termin sa unesenim ID-om više ne postoji.";
            return;
        }

        if (cilj->getKorisnickoImeTrenera() != korisnickoImeTrenera || cilj->getStatus() != "zakazan")
        {
            porukaGreske = "Termin više nije dostupan za uklanjanje.";
            return;
        }

        if (vrijeme::razlikaUMinutama(vrijeme::trenutnoVrijeme(), cilj->getDatumIVrijemePocetka()) <= 180)
        {
            porukaGreske = "Nije dozvoljeno uklanjanje termina za koji je do početka ostalo 3 sata ili manje.";
            return;
        }

        prijavljeniClanovi = getPrijavljeneClanove(id);
        listaCekanja = getClanoveNaListiCekanja(id);
        tipTreninga = cilj->getTipTreninga();
        pocetak = cilj->getDatumIVrijemePocetka();

        cilj->setStatus("otkazan");
        redovi[*indeksCilja] = cilj->uRed();
        uklonjeno = true;
    });

    if (uklonjeno)
    {
        std::time_t vrijemeSlanja = vrijeme::trenutnoVrijeme();
        std::string porukaObavjestenja = "Grupni trening '" + tipTreninga +
                                         "' (ID: " + std::to_string(id) + ", " +
                                         vrijeme::formatirajVrijeme(pocetak) +
                                         ") je uklonjen iz rasporeda.";

        for (const std::string& clanId : prijavljeniClanovi)
        {
            Obavjestenje::posaljiObavjestenje(clanId, "clan", porukaObavjestenja, vrijemeSlanja, putanjaObavjestenja);
        }

        for (const std::string& clanId : listaCekanja)
        {
            if (std::find(prijavljeniClanovi.begin(), prijavljeniClanovi.end(), clanId) == prijavljeniClanovi.end())
            {
                Obavjestenje::posaljiObavjestenje(clanId, "clan", porukaObavjestenja, vrijemeSlanja, putanjaObavjestenja);
            }
        }

        std::cout << "Termin grupnog treninga (ID: " << id << ") je uspješno uklonjen (označen kao otkazan).\n";
    }
    else
    {
        std::cout << "Greška: " << porukaGreske << "\n";
    }
}

void UpravljanjeGrupnimTreninzima::prikaziSedmicniRasporedTrenera(const std::string& korisnickoImeTrenera,
                                                                  const std::filesystem::path& putanja)
{
    std::vector<GrupniTrening> sviTreninzi = ucitajTreninge(putanja);

    std::time_t sada = vrijeme::trenutnoVrijeme();
    std::time_t ponedjeljak = pocetakTekuceSedmice(sada);
    std::time_t nedjelja = vrijeme::dodajDane(ponedjeljak, 6);

    std::vector<GrupniTrening> sedmicniTreninzi;
    for (const GrupniTrening& trening : sviTreninzi)
    {
        if (trening.getKorisnickoImeTrenera() != korisnickoImeTrenera)
        {
            continue;
        }

        long razlikaDana = vrijeme::razlikaUDanima(ponedjeljak, trening.getDatumIVrijemePocetka());
        if (razlikaDana >= 0 && razlikaDana <= 6)
        {
            sedmicniTreninzi.push_back(trening);
        }
    }

    std::sort(sedmicniTreninzi.begin(),
              sedmicniTreninzi.end(),
              [](const GrupniTrening& a, const GrupniTrening& b)
              {
                  if (a.getDatumIVrijemePocetka() != b.getDatumIVrijemePocetka())
                  {
                      return a.getDatumIVrijemePocetka() < b.getDatumIVrijemePocetka();
                  }
                  return a.getId() < b.getId();
              });

    std::cout << "=== Sedmični raspored grupnih treninga ("
              << vrijeme::formatirajDatum(ponedjeljak) << " - "
              << vrijeme::formatirajDatum(nedjelja) << ") ===\n";

    if (sedmicniTreninzi.empty())
    {
        std::cout << "Nema grupnih treninga u tekućoj sedmici.\n";
        return;
    }

    for (const GrupniTrening& trening : sedmicniTreninzi)
    {
        long danIndeks = vrijeme::razlikaUDanima(ponedjeljak, trening.getDatumIVrijemePocetka());
        std::cout << "[ID: " << trening.getId() << "] "
                  << nazivDanaUSedmici(danIndeks) << ", "
                  << vrijeme::formatirajVrijeme(trening.getDatumIVrijemePocetka())
                  << " (" << trening.getTrajanjeMinuti() << " min) | "
                  << trening.getTipTreninga()
                  << " | Učesnici: " << trening.getMinUcesnika() << "-" << trening.getMaxUcesnika()
                  << " | Status: " << trening.getStatus() << "\n";
    }
}

void UpravljanjeGrupnimTreninzima::prikaziMeniTrenera(const KorisnickiNalog& prijavljeniNalog,
                                                      const std::filesystem::path& putanja,
                                                      const std::filesystem::path& putanjaZaposleni,
                                                      const std::filesystem::path& putanjaObavjestenja)
{
    while (true)
    {
        prikaziSedmicniRasporedTrenera(prijavljeniNalog.getKorisnickoIme(), putanja);

        int izbor = unos::prikaziMeni(
            "Upravljanje grupnim treninzima",
            {"Dodaj termin grupnog treninga",
             "Izmijeni termin grupnog treninga",
             "Ukloni termin grupnog treninga"},
            "Nazad");

        if (izbor == 0)
        {
            break;
        }

        dogadjaji::obradiVremenskeDogadjaje();
        if (izbor == 1)
        {
            dodajTermin(prijavljeniNalog.getKorisnickoIme(), putanja, putanjaZaposleni);
        }
        else if (izbor == 2)
        {
            izmijeniTermin(prijavljeniNalog.getKorisnickoIme(), putanja, putanjaZaposleni, putanjaObavjestenja);
        }
        else if (izbor == 3)
        {
            ukloniTermin(prijavljeniNalog.getKorisnickoIme(), putanja, putanjaObavjestenja);
        }
        unos::pauziraj();
        unos::ocistiEkran();
    }
}
