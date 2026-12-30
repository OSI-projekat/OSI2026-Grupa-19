#include "UpravljanjeDostupnoscu.h"
#include "Dogadjaji.h"
#include "GrupniTrening.h"
#include "Obavjestenje.h"
#include "SkladisteFajlova.h"
#include "Unos.h"
#include "UpravljanjeGrupnimTreninzima.h"
#include "Vrijeme.h"

#include <algorithm>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace
{
    bool terminiSePreklapaju(std::time_t pocetakA,
                             std::time_t krajA,
                             std::time_t pocetakB,
                             std::time_t krajB)
    {
        return pocetakA < krajB && pocetakB < krajA;
    }

    std::time_t krajGrupnogTreninga(const GrupniTrening& trening)
    {
        return trening.getDatumIVrijemePocetka() +
               static_cast<std::time_t>(trening.getTrajanjeMinuti()) * 60;
    }

    std::string formatirajSatIMinut(std::time_t vrijeme)
    {
        std::tm* lokalno = std::localtime(&vrijeme);
        if (lokalno == nullptr)
        {
            throw std::runtime_error("Greška pri formatiranju vremena.");
        }
        std::ostringstream tok;
        tok << std::put_time(lokalno, "%H:%M");
        return tok.str();
    }

    std::string formatirajRasponTermina(const TerminDostupnosti& termin)
    {
        return vrijeme::formatirajDatum(termin.getDatum()) + " " +
               formatirajSatIMinut(termin.getVrijemePocetka()) + "-" +
               formatirajSatIMinut(termin.getVrijemeKraja());
    }

    bool validirajOsnovnoVrijemeTermina(std::time_t datum,
                                         std::time_t vrijemePocetka,
                                         std::time_t vrijemeKraja,
                                         std::time_t sada,
                                         std::string& porukaGreske)
    {
        if (datum <= 0 || vrijemePocetka <= 0 || vrijemeKraja <= 0)
        {
            porukaGreske = "Greška: datum i vrijeme termina nisu ispravni.";
            return false;
        }
        if (!vrijeme::istiDan(datum, vrijemePocetka) ||
            !vrijeme::istiDan(datum, vrijemeKraja))
        {
            porukaGreske = "Greška: vrijeme početka i kraja moraju biti istog datuma.";
            return false;
        }
        if (vrijemeKraja <= vrijemePocetka)
        {
            porukaGreske = "Greška: vrijeme kraja mora biti nakon vremena početka.";
            return false;
        }
        if (vrijemePocetka <= sada)
        {
            porukaGreske = "Greška: termin mora biti u budućnosti.";
            return false;
        }
        return true;
    }

    bool imaPreklapanjeSaGrupnimTreningom(const std::string& trenerId,
                                          std::time_t pocetak,
                                          std::time_t kraj,
                                          const std::filesystem::path& putanjaTreninzi,
                                          std::string& porukaGreske)
    {
        for (const GrupniTrening& trening : UpravljanjeGrupnimTreninzima::ucitajTreninge(putanjaTreninzi))
        {
            if (trening.getKorisnickoImeTrenera() != trenerId ||
                trening.getStatus() != "zakazan")
            {
                continue;
            }

            if (terminiSePreklapaju(pocetak,
                                    kraj,
                                    trening.getDatumIVrijemePocetka(),
                                    krajGrupnogTreninga(trening)))
            {
                porukaGreske = "Greška: termin se preklapa sa zakazanim grupnim treningom '" +
                               trening.getTipTreninga() + "' (" +
                               vrijeme::formatirajVrijeme(trening.getDatumIVrijemePocetka()) +
                               ", ID: " + std::to_string(trening.getId()) + ").";
                return true;
            }
        }
        return false;
    }

    bool imaPreklapanjeSaPostojecimTerminima(const std::vector<TerminDostupnosti>& postojeciTermini,
                                             const std::string& trenerId,
                                             std::time_t pocetak,
                                             std::time_t kraj,
                                             int ignorisaniTerminId,
                                             std::string& porukaGreske)
    {
        for (const TerminDostupnosti& termin : postojeciTermini)
        {
            if (termin.getId() == ignorisaniTerminId ||
                termin.getTrenerId() != trenerId ||
                termin.getStatus() == "uklonjen")
            {
                continue;
            }

            if (terminiSePreklapaju(pocetak,
                                    kraj,
                                    termin.getVrijemePocetka(),
                                    termin.getVrijemeKraja()))
            {
                if (termin.getStatus() == "zauzet")
                {
                    porukaGreske = "Greška: termin se preklapa sa potvrđenim personalnim treningom (" +
                                   formatirajRasponTermina(termin) + ", ID: " +
                                   std::to_string(termin.getId()) + ").";
                }
                else
                {
                    porukaGreske = "Greška: termin se preklapa sa postojećim slobodnim terminom (" +
                                   formatirajRasponTermina(termin) + ", ID: " +
                                   std::to_string(termin.getId()) + ").";
                }
                return true;
            }
        }
        return false;
    }

    bool parsirajSatIMinut(const std::string& tekst, int& sati, int& minuti)
    {
        std::istringstream tok(tekst);
        char dvotacka = '\0';
        tok >> sati >> dvotacka >> minuti;
        if (!tok || dvotacka != ':')
        {
            return false;
        }
        char visak = '\0';
        if (tok >> visak)
        {
            return false;
        }
        return sati >= 0 && sati <= 23 && minuti >= 0 && minuti <= 59;
    }

    std::time_t unesiVrijemeNaDatum(const std::string& poruka, std::time_t datum)
    {
        std::string datumStr = vrijeme::formatirajDatum(datum);
        while (true)
        {
            std::string unosVremena = unos::unesiTekst(poruka);
            int sati = 0;
            int minuti = 0;
            std::time_t rezultat = 0;
            if (parsirajSatIMinut(unosVremena, sati, minuti) &&
                vrijeme::parsirajVrijeme(datumStr + " " + unosVremena, rezultat))
            {
                return rezultat;
            }
            std::cout << "Greška: vrijeme nije ispravno. Primjer: 14:30\n";
        }
    }

    void unesiPodatkeTermina(std::time_t& datum,
                             std::time_t& vrijemePocetka,
                             std::time_t& vrijemeKraja)
    {
        datum = unos::unesiDatum("Datum termina (dd.mm.gggg.): ");
        vrijemePocetka = unesiVrijemeNaDatum("Vrijeme početka (HH:MM): ", datum);
        vrijemeKraja = unesiVrijemeNaDatum("Vrijeme kraja (HH:MM): ", datum);
    }
}

std::vector<TerminDostupnosti> UpravljanjeDostupnoscu::ucitajTermine(
    const std::filesystem::path& putanjaTermini)
{
    std::vector<std::string> redovi = SkladisteFajlova::procitajRedove(putanjaTermini);
    std::vector<TerminDostupnosti> termini;
    termini.reserve(redovi.size());

    for (const std::string& red : redovi)
    {
        termini.push_back(TerminDostupnosti::izReda(red));
    }

    return termini;
}

bool UpravljanjeDostupnoscu::imaPreklapanjeSaZauzetimTerminom(
    const std::string& trenerId,
    std::time_t pocetak,
    std::time_t kraj,
    const std::filesystem::path& putanjaTermini)
{
    if (trenerId.empty() || kraj <= pocetak)
    {
        return false;
    }

    for (const TerminDostupnosti& termin : ucitajTermine(putanjaTermini))
    {
        if (termin.getTrenerId() == trenerId &&
            termin.getStatus() == "zauzet" &&
            terminiSePreklapaju(pocetak,
                                kraj,
                                termin.getVrijemePocetka(),
                                termin.getVrijemeKraja()))
        {
            return true;
        }
    }
    return false;
}

std::size_t UpravljanjeDostupnoscu::odbijZahtjeveNaCekanjuZaTermin(
    int terminId,
    const std::string& porukaObavjestenja,
    std::time_t sada,
    const std::filesystem::path& putanjaZahtjevi,
    const std::filesystem::path& putanjaObavjestenja)
{
    // TODO (Issue #21): Učitati sve zahtjeve za personalni trening na čekanju za terminId iz putanjaZahtjevi,
    // označiti ih kao odbijene i poslati obavještenje svakom članu preko Obavjestenje::posaljiObavjestenje.
    (void)terminId;
    (void)porukaObavjestenja;
    (void)sada;
    (void)putanjaZahtjevi;
    (void)putanjaObavjestenja;
    return 0;
}

bool UpravljanjeDostupnoscu::dodajSlobodanTermin(
    const std::string& trenerId,
    std::time_t datum,
    std::time_t vrijemePocetka,
    std::time_t vrijemeKraja,
    std::string& poruka,
    const std::filesystem::path& putanjaTermini,
    const std::filesystem::path& putanjaTreninzi,
    std::optional<std::time_t> referentnoVrijeme)
{
    if (trenerId.empty())
    {
        poruka = "Greška: identifikator trenera ne smije biti prazan.";
        return false;
    }

    std::time_t sada = referentnoVrijeme.has_value()
        ? referentnoVrijeme.value()
        : vrijeme::trenutnoVrijeme();

    if (!validirajOsnovnoVrijemeTermina(datum, vrijemePocetka, vrijemeKraja, sada, poruka))
    {
        return false;
    }

    if (imaPreklapanjeSaGrupnimTreningom(trenerId, vrijemePocetka, vrijemeKraja, putanjaTreninzi, poruka))
    {
        return false;
    }

    bool dodat = false;
    int noviId = 0;

    SkladisteFajlova::izmijeniRedove(putanjaTermini, [&](std::vector<std::string>& redovi)
    {
        std::vector<TerminDostupnosti> postojeci;
        postojeci.reserve(redovi.size());

        int najveciId = 0;
        for (const std::string& red : redovi)
        {
            TerminDostupnosti termin = TerminDostupnosti::izReda(red);
            if (termin.getId() > najveciId)
            {
                najveciId = termin.getId();
            }
            postojeci.push_back(termin);
        }

        if (imaPreklapanjeSaPostojecimTerminima(
                postojeci, trenerId, vrijemePocetka, vrijemeKraja, -1, poruka))
        {
            return;
        }

        noviId = najveciId + 1;
        TerminDostupnosti noviTermin(
            noviId, trenerId, datum, vrijemePocetka, vrijemeKraja, "slobodan");
        redovi.push_back(noviTermin.uRed());
        dodat = true;
    });

    if (dodat)
    {
        poruka = "Slobodan termin je uspješno dodat (ID: " + std::to_string(noviId) + ").";
        return true;
    }

    if (poruka.empty())
    {
        poruka = "Greška pri dodavanju slobodnog termina.";
    }
    return false;
}

bool UpravljanjeDostupnoscu::izmijeniSlobodanTermin(
    const std::string& trenerId,
    int terminId,
    std::time_t noviDatum,
    std::time_t novoVrijemePocetka,
    std::time_t novoVrijemeKraja,
    std::string& poruka,
    const std::filesystem::path& putanjaTermini,
    const std::filesystem::path& putanjaTreninzi,
    const std::filesystem::path& putanjaZahtjevi,
    const std::filesystem::path& putanjaObavjestenja,
    std::optional<std::time_t> referentnoVrijeme)
{
    if (trenerId.empty() || terminId <= 0)
    {
        poruka = "Greška: neispravan identifikator trenera ili termina.";
        return false;
    }

    std::time_t sada = referentnoVrijeme.has_value()
        ? referentnoVrijeme.value()
        : vrijeme::trenutnoVrijeme();

    if (!validirajOsnovnoVrijemeTermina(
            noviDatum, novoVrijemePocetka, novoVrijemeKraja, sada, poruka))
    {
        return false;
    }

    if (imaPreklapanjeSaGrupnimTreningom(
            trenerId, novoVrijemePocetka, novoVrijemeKraja, putanjaTreninzi, poruka))
    {
        return false;
    }

    bool izmijenjen = false;
    std::string stariOpis;
    std::string noviOpis;

    SkladisteFajlova::izmijeniRedove(putanjaTermini, [&](std::vector<std::string>& redovi)
    {
        std::vector<TerminDostupnosti> postojeci;
        postojeci.reserve(redovi.size());

        std::optional<std::size_t> ciljniIndeks = std::nullopt;
        for (std::size_t i = 0; i < redovi.size(); ++i)
        {
            TerminDostupnosti termin = TerminDostupnosti::izReda(redovi[i]);
            if (termin.getId() == terminId && termin.getTrenerId() == trenerId)
            {
                ciljniIndeks = i;
            }
            postojeci.push_back(termin);
        }

        if (!ciljniIndeks.has_value())
        {
            poruka = "Greška: termin sa izabranim ID-om nije pronađen za ovog trenera.";
            return;
        }

        TerminDostupnosti& ciljni = postojeci[*ciljniIndeks];
        if (ciljni.getStatus() == "uklonjen")
        {
            poruka = "Greška: izabrani termin je već uklonjen.";
            return;
        }
        if (ciljni.getStatus() == "zauzet")
        {
            poruka = "Greška: izmjena nije dozvoljena jer za ovaj termin postoji potvrđen personalni trening.";
            return;
        }

        if (imaPreklapanjeSaPostojecimTerminima(
                postojeci, trenerId, novoVrijemePocetka, novoVrijemeKraja, terminId, poruka))
        {
            return;
        }

        stariOpis = formatirajRasponTermina(ciljni);
        ciljni.setVrijemeTermina(noviDatum, novoVrijemePocetka, novoVrijemeKraja);
        noviOpis = formatirajRasponTermina(ciljni);
        redovi[*ciljniIndeks] = ciljni.uRed();
        izmijenjen = true;
    });

    if (!izmijenjen)
    {
        if (poruka.empty())
        {
            poruka = "Greška pri izmjeni slobodnog termina.";
        }
        return false;
    }

    std::string porukaOdbijanja =
        "Vaš zahtjev za personalni trening u terminu " + stariOpis +
        " je odbijen jer je trener " + trenerId + " izmijenio termin dostupnosti na " +
        noviOpis + ".";
    std::size_t brojOdbijenih = odbijZahtjeveNaCekanjuZaTermin(
        terminId, porukaOdbijanja, sada, putanjaZahtjevi, putanjaObavjestenja);

    poruka = "Slobodan termin ID " + std::to_string(terminId) + " je uspješno izmijenjen (" +
             noviOpis + ").";
    if (brojOdbijenih > 0)
    {
        poruka += " Odbijeno zahtjeva na čekanju: " + std::to_string(brojOdbijenih) + ".";
    }
    return true;
}

bool UpravljanjeDostupnoscu::obrisiSlobodanTermin(
    const std::string& trenerId,
    int terminId,
    std::string& poruka,
    const std::filesystem::path& putanjaTermini,
    const std::filesystem::path& putanjaZahtjevi,
    const std::filesystem::path& putanjaObavjestenja,
    std::optional<std::time_t> referentnoVrijeme)
{
    if (trenerId.empty() || terminId <= 0)
    {
        poruka = "Greška: neispravan identifikator trenera ili termina.";
        return false;
    }

    std::time_t sada = referentnoVrijeme.has_value()
        ? referentnoVrijeme.value()
        : vrijeme::trenutnoVrijeme();

    bool uklonjen = false;
    std::string opisTermina;

    SkladisteFajlova::izmijeniRedove(putanjaTermini, [&](std::vector<std::string>& redovi)
    {
        for (std::string& red : redovi)
        {
            TerminDostupnosti termin = TerminDostupnosti::izReda(red);
            if (termin.getId() != terminId || termin.getTrenerId() != trenerId)
            {
                continue;
            }

            if (termin.getStatus() == "uklonjen")
            {
                poruka = "Greška: izabrani termin je već uklonjen.";
                return;
            }
            if (termin.getStatus() == "zauzet")
            {
                poruka = "Greška: brisanje nije dozvoljeno jer za ovaj termin postoji potvrđen personalni trening.";
                return;
            }

            opisTermina = formatirajRasponTermina(termin);
            termin.setStatus("uklonjen");
            red = termin.uRed();
            uklonjen = true;
            return;
        }

        poruka = "Greška: termin sa izabranim ID-om nije pronađen za ovog trenera.";
    });

    if (!uklonjen)
    {
        if (poruka.empty())
        {
            poruka = "Greška pri brisanju slobodnog termina.";
        }
        return false;
    }

    std::string porukaOdbijanja =
        "Vaš zahtjev za personalni trening u terminu " + opisTermina +
        " je odbijen jer je trener " + trenerId + " uklonio taj termin dostupnosti.";
    std::size_t brojOdbijenih = odbijZahtjeveNaCekanjuZaTermin(
        terminId, porukaOdbijanja, sada, putanjaZahtjevi, putanjaObavjestenja);

    poruka = "Slobodan termin ID " + std::to_string(terminId) + " (" + opisTermina + ") je uklonjen.";
    if (brojOdbijenih > 0)
    {
        poruka += " Odbijeno zahtjeva na čekanju: " + std::to_string(brojOdbijenih) + ".";
    }
    return true;
}

void UpravljanjeDostupnoscu::ukloniSlobodneTermineIOdbijZahtjeveUIntervalu(
    const std::string& trenerId,
    std::time_t pocetak,
    std::time_t kraj,
    const std::filesystem::path& putanjaTermini,
    const std::filesystem::path& putanjaZahtjevi,
    const std::filesystem::path& putanjaObavjestenja)
{
    if (trenerId.empty() || kraj <= pocetak)
    {
        return;
    }

    std::time_t sada = vrijeme::trenutnoVrijeme();
    std::vector<std::pair<int, std::string>> uklonjeniTermini;

    SkladisteFajlova::izmijeniRedove(putanjaTermini, [&](std::vector<std::string>& redovi)
    {
        for (std::string& red : redovi)
        {
            TerminDostupnosti termin = TerminDostupnosti::izReda(red);
            if (termin.getTrenerId() == trenerId &&
                termin.getStatus() == "slobodan" &&
                terminiSePreklapaju(pocetak,
                                    kraj,
                                    termin.getVrijemePocetka(),
                                    termin.getVrijemeKraja()))
            {
                uklonjeniTermini.push_back({termin.getId(), formatirajRasponTermina(termin)});
                termin.setStatus("uklonjen");
                red = termin.uRed();
            }
        }
    });

    for (const auto& par : uklonjeniTermini)
    {
        std::string porukaOdbijanja =
            "Vaš zahtjev za personalni trening u terminu " + par.second +
            " je odbijen jer je trener " + trenerId + " preuzeo grupni trening u tom terminu.";
        odbijZahtjeveNaCekanjuZaTermin(
            par.first, porukaOdbijanja, sada, putanjaZahtjevi, putanjaObavjestenja);
    }
}

void UpravljanjeDostupnoscu::prikaziDostupnostIRasporedTrenera(
    const std::string& trenerId,
    const std::filesystem::path& putanjaTermini,
    const std::filesystem::path& putanjaTreninzi)
{
    std::time_t sada = vrijeme::trenutnoVrijeme();

    std::vector<TerminDostupnosti> slobodniTermini;
    std::vector<TerminDostupnosti> zakazaniPersonalni;
    for (const TerminDostupnosti& termin : ucitajTermine(putanjaTermini))
    {
        if (termin.getTrenerId() != trenerId || termin.getVrijemeKraja() <= sada)
        {
            continue;
        }
        if (termin.getStatus() == "slobodan")
        {
            slobodniTermini.push_back(termin);
        }
        else if (termin.getStatus() == "zauzet")
        {
            zakazaniPersonalni.push_back(termin);
        }
    }

    auto sortirajTermine = [](const TerminDostupnosti& a, const TerminDostupnosti& b)
    {
        if (a.getVrijemePocetka() != b.getVrijemePocetka())
        {
            return a.getVrijemePocetka() < b.getVrijemePocetka();
        }
        return a.getId() < b.getId();
    };
    std::sort(slobodniTermini.begin(), slobodniTermini.end(), sortirajTermine);
    std::sort(zakazaniPersonalni.begin(), zakazaniPersonalni.end(), sortirajTermine);

    std::vector<GrupniTrening> zakazaniGrupni;
    for (const GrupniTrening& trening : UpravljanjeGrupnimTreninzima::ucitajTreninge(putanjaTreninzi))
    {
        if (trening.getKorisnickoImeTrenera() == trenerId &&
            trening.getStatus() == "zakazan" &&
            krajGrupnogTreninga(trening) > sada)
        {
            zakazaniGrupni.push_back(trening);
        }
    }
    std::sort(zakazaniGrupni.begin(),
              zakazaniGrupni.end(),
              [](const GrupniTrening& a, const GrupniTrening& b)
              {
                  if (a.getDatumIVrijemePocetka() != b.getDatumIVrijemePocetka())
                  {
                      return a.getDatumIVrijemePocetka() < b.getDatumIVrijemePocetka();
                  }
                  return a.getId() < b.getId();
              });

    std::cout << "=== Moji slobodni termini za personalne treninge ===\n";
    if (slobodniTermini.empty())
    {
        std::cout << "Nemate definisanih budućih slobodnih termina.\n";
    }
    else
    {
        for (const TerminDostupnosti& termin : slobodniTermini)
        {
            std::cout << "[ID: " << termin.getId() << "] "
                      << formatirajRasponTermina(termin)
                      << " | Status: " << termin.getStatus() << "\n";
        }
    }

    std::cout << "\n=== Zakazani personalni treninzi ===\n";
    if (zakazaniPersonalni.empty())
    {
        std::cout << "Nemate potvrđenih budućih personalnih treninga.\n";
    }
    else
    {
        for (const TerminDostupnosti& termin : zakazaniPersonalni)
        {
            std::cout << "[ID: " << termin.getId() << "] "
                      << formatirajRasponTermina(termin)
                      << " | Status: " << termin.getStatus() << "\n";
        }
    }

    std::cout << "\n=== Zakazani grupni treninzi ===\n";
    if (zakazaniGrupni.empty())
    {
        std::cout << "Nemate budućih zakazanih grupnih treninga.\n";
    }
    else
    {
        for (const GrupniTrening& trening : zakazaniGrupni)
        {
            std::cout << "[ID: " << trening.getId() << "] "
                      << vrijeme::formatirajVrijeme(trening.getDatumIVrijemePocetka())
                      << " (" << trening.getTrajanjeMinuti() << " min) | "
                      << trening.getTipTreninga() << "\n";
        }
    }
}

void UpravljanjeDostupnoscu::prikaziMeniTrenera(
    const KorisnickiNalog& prijavljeniNalog,
    const std::filesystem::path& putanjaTermini,
    const std::filesystem::path& putanjaTreninzi,
    const std::filesystem::path& putanjaZahtjevi,
    const std::filesystem::path& putanjaObavjestenja)
{
    const std::string& trenerId = prijavljeniNalog.getKorisnickoIme();

    while (true)
    {
        prikaziDostupnostIRasporedTrenera(trenerId, putanjaTermini, putanjaTreninzi);

        int izbor = unos::prikaziMeni(
            "Dostupnost za personalne treninge",
            {
                "Dodaj slobodan termin",
                "Izmijeni slobodan termin",
                "Obriši slobodan termin"
            },
            "Nazad");

        if (izbor == 0)
        {
            break;
        }

        dogadjaji::obradiVremenskeDogadjaje();

        if (izbor == 1)
        {
            prikaziDostupnostIRasporedTrenera(trenerId, putanjaTermini, putanjaTreninzi);
            std::cout << "\n=== Dodavanje slobodnog termina ===\n";

            std::time_t datum = 0;
            std::time_t vrijemePocetka = 0;
            std::time_t vrijemeKraja = 0;
            unesiPodatkeTermina(datum, vrijemePocetka, vrijemeKraja);

            int potvrda = unos::prikaziMeni(
                "Potvrda dodavanja slobodnog termina (" +
                    vrijeme::formatirajDatum(datum) + " " +
                    formatirajSatIMinut(vrijemePocetka) + "-" +
                    formatirajSatIMinut(vrijemeKraja) + ")",
                {"Potvrdi dodavanje"},
                "Odustani");
            if (potvrda == 1)
            {
                std::string poruka;
                dodajSlobodanTermin(
                    trenerId,
                    datum,
                    vrijemePocetka,
                    vrijemeKraja,
                    poruka,
                    putanjaTermini,
                    putanjaTreninzi);
                std::cout << poruka << "\n";
            }
            else
            {
                std::cout << "Dodavanje termina je otkazano.\n";
            }
        }
        else if (izbor == 2)
        {
            prikaziDostupnostIRasporedTrenera(trenerId, putanjaTermini, putanjaTreninzi);
            int terminId = unos::unesiCijeliBroj(
                "\nUnesite ID slobodnog termina za izmjenu (0 za povratak): ",
                0,
                1000000);
            if (terminId == 0)
            {
                unos::ocistiEkran();
                continue;
            }

            std::time_t noviDatum = 0;
            std::time_t novoVrijemePocetka = 0;
            std::time_t novoVrijemeKraja = 0;
            unesiPodatkeTermina(noviDatum, novoVrijemePocetka, novoVrijemeKraja);

            int potvrda = unos::prikaziMeni(
                "Potvrda izmjene termina ID " + std::to_string(terminId) + " (" +
                    vrijeme::formatirajDatum(noviDatum) + " " +
                    formatirajSatIMinut(novoVrijemePocetka) + "-" +
                    formatirajSatIMinut(novoVrijemeKraja) + ")",
                {"Potvrdi izmjenu"},
                "Odustani");
            if (potvrda == 1)
            {
                std::string poruka;
                izmijeniSlobodanTermin(
                    trenerId,
                    terminId,
                    noviDatum,
                    novoVrijemePocetka,
                    novoVrijemeKraja,
                    poruka,
                    putanjaTermini,
                    putanjaTreninzi,
                    putanjaZahtjevi,
                    putanjaObavjestenja);
                std::cout << poruka << "\n";
            }
            else
            {
                std::cout << "Izmjena termina je otkazana.\n";
            }
        }
        else if (izbor == 3)
        {
            prikaziDostupnostIRasporedTrenera(trenerId, putanjaTermini, putanjaTreninzi);
            int terminId = unos::unesiCijeliBroj(
                "\nUnesite ID slobodnog termina za brisanje (0 za povratak): ",
                0,
                1000000);
            if (terminId == 0)
            {
                unos::ocistiEkran();
                continue;
            }

            int potvrda = unos::prikaziMeni(
                "Potvrda brisanja termina ID " + std::to_string(terminId),
                {"Potvrdi brisanje"},
                "Odustani");
            if (potvrda == 1)
            {
                std::string poruka;
                obrisiSlobodanTermin(
                    trenerId,
                    terminId,
                    poruka,
                    putanjaTermini,
                    putanjaZahtjevi,
                    putanjaObavjestenja);
                std::cout << poruka << "\n";
            }
            else
            {
                std::cout << "Brisanje termina je otkazano.\n";
            }
        }

        unos::pauziraj();
        unos::ocistiEkran();
    }
}
