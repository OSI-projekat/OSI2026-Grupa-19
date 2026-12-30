#include "UpravljanjeIzvjestajima.h"

#include "Clanarina.h"
#include "Dogadjaji.h"
#include "GrupniTrening.h"
#include "Posjeta.h"
#include "PrijavaGrupnog.h"
#include "SkladisteFajlova.h"
#include "TerminDostupnosti.h"
#include "Unos.h"
#include "Uplata.h"
#include "Vrijeme.h"
#include "ZahtjevPersonalnog.h"
#include "Zaposleni.h"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <unordered_set>

namespace
{
    bool jePrestupnaGodina(int godina)
    {
        return (godina % 4 == 0 && godina % 100 != 0) || (godina % 400 == 0);
    }

    int brojDanaUMjesecu(int mjesec, int godina)
    {
        switch (mjesec)
        {
            case 2:
                return jePrestupnaGodina(godina) ? 29 : 28;
            case 4:
            case 6:
            case 9:
            case 11:
                return 30;
            default:
                return 31;
        }
    }

    bool sadrziSamoCifre(const std::string& tekst)
    {
        if (tekst.empty())
        {
            return false;
        }

        for (unsigned char znak : tekst)
        {
            if (!std::isdigit(znak))
            {
                return false;
            }
        }
        return true;
    }

    bool jeUPeriodu(std::time_t trenutak, const PeriodIzvjestaja& period)
    {
        return trenutak >= period.pocetak && trenutak < period.kraj;
    }

    std::string nazivTipaPaketa(const std::string& tip)
    {
        if (tip == "trajanje")
        {
            return "Vremenski";
        }
        if (tip == "dolasci")
        {
            return "Broj dolazaka";
        }
        if (tip == "personalni")
        {
            return "Personalni";
        }
        return tip.empty() ? "Nepoznat" : tip;
    }

    std::string formatirajDecimalni(double vrijednost)
    {
        std::ostringstream tok;
        tok << std::fixed << std::setprecision(2) << vrijednost;
        return tok.str();
    }

    std::string formatirajSatInterval(int sat)
    {
        std::ostringstream tok;
        tok << std::setw(2) << std::setfill('0') << sat << ":00 - "
            << std::setw(2) << std::setfill('0') << ((sat + 1) % 24) << ":00";
        return tok.str();
    }

    std::optional<PeriodIzvjestaja> izaberiPeriodIzvjestaja()
    {
        int izborPerioda = unos::prikaziMeni(
            "Izbor perioda izvještaja",
            {"Dnevni izvještaj", "Mjesečni izvještaj"},
            "Povratak");

        if (izborPerioda == 0)
        {
            return std::nullopt;
        }

        if (izborPerioda == 1)
        {
            std::time_t datum = unos::unesiDatum("Unesite datum (DD.MM.GGGG.): ");
            return UpravljanjeIzvjestajima::kreirajDnevniPeriod(datum);
        }

        while (true)
        {
            std::string unosMjeseca = unos::unesiTekst("Unesite mjesec i godinu (MM.GGGG.): ");
            int mjesec = 0;
            int godina = 0;
            if (UpravljanjeIzvjestajima::parsirajMjesecIGodinu(unosMjeseca, mjesec, godina))
            {
                return UpravljanjeIzvjestajima::kreirajMjesecniPeriod(mjesec, godina);
            }
            std::cout << "Greška: neispravan format mjeseca i godine. Primjer: 12.2026.\n";
        }
    }

    void prikaziIzvjestajPrihoda(const PeriodIzvjestaja& period, const IzvjestajPrihoda& izvjestaj)
    {
        std::cout << "\n=== Prihodi po vrstama paketa ("
                  << (period.jeMjesecni ? "mjesečni: " : "dnevni: ")
                  << period.oznaka << ") ===\n";

        if (izvjestaj.stavke.empty())
        {
            std::cout << "Nema evidentiranih uplata za izabrani period (" << period.oznaka << ").\n";
            return;
        }

        std::cout << std::left
                  << std::setw(30) << "Paket"
                  << std::setw(18) << "Tip paketa"
                  << std::right
                  << std::setw(12) << "Br. uplata"
                  << std::setw(16) << "Prihod (KM)" << '\n';
        std::cout << std::string(76, '-') << '\n';

        for (const StavkaPrihodaPaketa& stavka : izvjestaj.stavke)
        {
            std::cout << std::left
                      << std::setw(30) << stavka.nazivPaketa
                      << std::setw(18) << nazivTipaPaketa(stavka.tipPaketa)
                      << std::right
                      << std::setw(12) << stavka.brojUplata
                      << std::setw(16) << formatirajDecimalni(stavka.ukupanIznos) << '\n';
        }

        std::cout << std::string(76, '-') << '\n';
        std::cout << std::left
                  << std::setw(48) << "UKUPNO"
                  << std::right
                  << std::setw(12) << izvjestaj.ukupnoUplata
                  << std::setw(16) << formatirajDecimalni(izvjestaj.ukupanPrihod) << '\n';
    }

    void prikaziIzvjestajPosjecenosti(const PeriodIzvjestaja& period, const IzvjestajPosjecenosti& izvjestaj)
    {
        std::cout << "\n=== Posjećenost po satima u toku dana ("
                  << (period.jeMjesecni ? "mjesečni: " : "dnevni: ")
                  << period.oznaka << ") ===\n";

        if (izvjestaj.ukupnoUlazaka == 0)
        {
            std::cout << "Nema evidentiranih posjeta za izabrani period (" << period.oznaka << ").\n";
            return;
        }

        if (period.jeMjesecni)
        {
            std::cout << std::left
                      << std::setw(18) << "Sat"
                      << std::right
                      << std::setw(16) << "Ukupno ulazaka"
                      << std::setw(18) << "Prosjek / dan" << '\n';
            std::cout << std::string(52, '-') << '\n';

            for (int sat = 0; sat < 24; ++sat)
            {
                int broj = izvjestaj.ulasciPoSatu[static_cast<std::size_t>(sat)];
                if (broj == 0)
                {
                    continue;
                }

                double prosjek = static_cast<double>(broj) / static_cast<double>(izvjestaj.brojDana);
                std::cout << std::left
                          << std::setw(18) << formatirajSatInterval(sat)
                          << std::right
                          << std::setw(16) << broj
                          << std::setw(18) << formatirajDecimalni(prosjek) << '\n';
            }

            double ukupanProsjek = static_cast<double>(izvjestaj.ukupnoUlazaka) /
                                   static_cast<double>(izvjestaj.brojDana);
            std::cout << std::string(52, '-') << '\n';
            std::cout << std::left
                      << std::setw(18) << "UKUPNO"
                      << std::right
                      << std::setw(16) << izvjestaj.ukupnoUlazaka
                      << std::setw(18) << formatirajDecimalni(ukupanProsjek) << '\n';
        }
        else
        {
            std::cout << std::left
                      << std::setw(18) << "Sat"
                      << std::right
                      << std::setw(16) << "Broj ulazaka" << '\n';
            std::cout << std::string(34, '-') << '\n';

            for (int sat = 0; sat < 24; ++sat)
            {
                int broj = izvjestaj.ulasciPoSatu[static_cast<std::size_t>(sat)];
                if (broj == 0)
                {
                    continue;
                }

                std::cout << std::left
                          << std::setw(18) << formatirajSatInterval(sat)
                          << std::right
                          << std::setw(16) << broj << '\n';
            }

            std::cout << std::string(34, '-') << '\n';
            std::cout << std::left
                      << std::setw(18) << "UKUPNO"
                      << std::right
                      << std::setw(16) << izvjestaj.ukupnoUlazaka << '\n';
        }
    }

    void prikaziIzvjestajPopunjenosti(const PeriodIzvjestaja& period, const IzvjestajPopunjenosti& izvjestaj)
    {
        std::cout << "\n=== Popunjenost grupnih treninga ("
                  << (period.jeMjesecni ? "mjesečni: " : "dnevni: ")
                  << period.oznaka << ") ===\n";

        if (izvjestaj.stavke.empty())
        {
            std::cout << "Nema neotkazanih grupnih treninga za izabrani period (" << period.oznaka << ").\n";
            return;
        }

        std::cout << std::left
                  << std::setw(20) << "Termin"
                  << std::setw(22) << "Tip treninga"
                  << std::setw(18) << "Trener"
                  << std::right
                  << std::setw(14) << "Prijav./Max"
                  << std::setw(14) << "Popunjenost" << '\n';
        std::cout << std::string(88, '-') << '\n';

        for (const StavkaPopunjenostiTreninga& stavka : izvjestaj.stavke)
        {
            std::string odnos = std::to_string(stavka.brojPrijavljenih) + "/" +
                                std::to_string(stavka.maxUcesnika);
            std::cout << std::left
                      << std::setw(20) << vrijeme::formatirajVrijeme(stavka.datumIVrijemePocetka)
                      << std::setw(22) << stavka.tipTreninga
                      << std::setw(18) << stavka.korisnickoImeTrenera
                      << std::right
                      << std::setw(14) << odnos
                      << std::setw(13) << formatirajDecimalni(stavka.procenatPopunjenosti) << "%\n";
        }

        std::cout << std::string(88, '-') << '\n';
        std::cout << "Ukupno treninga: " << izvjestaj.stavke.size()
                  << " | Prosječna popunjenost: "
                  << formatirajDecimalni(izvjestaj.prosjecnaPopunjenost) << "%\n";
    }

    void prikaziIzvjestajTreningaPoTreneru(const PeriodIzvjestaja& period,
                                           const IzvjestajTreningaPoTreneru& izvjestaj)
    {
        std::cout << "\n=== Broj održanih treninga po treneru ("
                  << (period.jeMjesecni ? "mjesečni: " : "dnevni: ")
                  << period.oznaka << ") ===\n";

        if (izvjestaj.stavke.empty())
        {
            std::cout << "Nema održanih treninga za izabrani period (" << period.oznaka << ").\n";
            return;
        }

        std::cout << std::left
                  << std::setw(34) << "Trener"
                  << std::right
                  << std::setw(10) << "Grupni"
                  << std::setw(14) << "Personalni"
                  << std::setw(10) << "Ukupno" << '\n';
        std::cout << std::string(68, '-') << '\n';

        for (const StavkaTreningaTrenera& stavka : izvjestaj.stavke)
        {
            std::string prikazTrenera = stavka.imeIPrezime.empty()
                ? stavka.korisnickoImeTrenera
                : (stavka.imeIPrezime + " (" + stavka.korisnickoImeTrenera + ")");

            std::cout << std::left
                      << std::setw(34) << prikazTrenera
                      << std::right
                      << std::setw(10) << stavka.brojGrupnih
                      << std::setw(14) << stavka.brojPersonalnih
                      << std::setw(10) << stavka.ukupno << '\n';
        }

        std::cout << std::string(68, '-') << '\n';
        std::cout << std::left
                  << std::setw(34) << "UKUPNO"
                  << std::right
                  << std::setw(10) << izvjestaj.ukupnoGrupnih
                  << std::setw(14) << izvjestaj.ukupnoPersonalnih
                  << std::setw(10) << izvjestaj.ukupnoSvih << '\n';
    }
}

bool UpravljanjeIzvjestajima::parsirajMjesecIGodinu(const std::string& tekst, int& mjesec, int& godina)
{
    std::size_t prvaTacka = tekst.find('.');
    if (prvaTacka == std::string::npos)
    {
        return false;
    }

    std::size_t drugaTacka = tekst.find('.', prvaTacka + 1);
    if (drugaTacka == std::string::npos || drugaTacka + 1 != tekst.size())
    {
        return false;
    }

    std::string mjesecTekst = tekst.substr(0, prvaTacka);
    std::string godinaTekst = tekst.substr(prvaTacka + 1, drugaTacka - prvaTacka - 1);

    if (mjesecTekst.size() < 1 || mjesecTekst.size() > 2 || godinaTekst.size() != 4)
    {
        return false;
    }
    if (!sadrziSamoCifre(mjesecTekst) || !sadrziSamoCifre(godinaTekst))
    {
        return false;
    }

    int parsiraniMjesec = std::stoi(mjesecTekst);
    int parsiranaGodina = std::stoi(godinaTekst);
    if (parsiraniMjesec < 1 || parsiraniMjesec > 12)
    {
        return false;
    }
    if (parsiranaGodina < 2000 || parsiranaGodina > 2100)
    {
        return false;
    }

    mjesec = parsiraniMjesec;
    godina = parsiranaGodina;
    return true;
}

PeriodIzvjestaja UpravljanjeIzvjestajima::kreirajDnevniPeriod(std::time_t datum)
{
    std::tm* lokalno = std::localtime(&datum);
    if (lokalno == nullptr)
    {
        throw std::invalid_argument("Neispravan datum za dnevni izvještaj.");
    }

    std::tm pocetakTm = *lokalno;
    pocetakTm.tm_hour = 0;
    pocetakTm.tm_min = 0;
    pocetakTm.tm_sec = 0;
    pocetakTm.tm_isdst = -1;

    std::tm krajTm = pocetakTm;
    krajTm.tm_mday += 1;
    krajTm.tm_isdst = -1;

    std::time_t pocetak = std::mktime(&pocetakTm);
    std::time_t kraj = std::mktime(&krajTm);
    if (pocetak == -1 || kraj == -1)
    {
        throw std::invalid_argument("Nije moguće odrediti opseg dnevnog izvještaja.");
    }

    PeriodIzvjestaja period;
    period.jeMjesecni = false;
    period.dan = pocetakTm.tm_mday;
    period.mjesec = pocetakTm.tm_mon + 1;
    period.godina = pocetakTm.tm_year + 1900;
    period.brojDana = 1;
    period.pocetak = pocetak;
    period.kraj = kraj;
    period.oznaka = vrijeme::formatirajDatum(pocetak);
    return period;
}

PeriodIzvjestaja UpravljanjeIzvjestajima::kreirajMjesecniPeriod(int mjesec, int godina)
{
    if (mjesec < 1 || mjesec > 12 || godina < 2000 || godina > 2100)
    {
        throw std::invalid_argument("Neispravan mjesec ili godina za mjesečni izvještaj.");
    }

    std::tm pocetakTm = {};
    pocetakTm.tm_mday = 1;
    pocetakTm.tm_mon = mjesec - 1;
    pocetakTm.tm_year = godina - 1900;
    pocetakTm.tm_isdst = -1;

    std::tm krajTm = {};
    krajTm.tm_mday = 1;
    krajTm.tm_mon = mjesec;
    krajTm.tm_year = godina - 1900;
    krajTm.tm_isdst = -1;

    std::time_t pocetak = std::mktime(&pocetakTm);
    std::time_t kraj = std::mktime(&krajTm);
    if (pocetak == -1 || kraj == -1)
    {
        throw std::invalid_argument("Nije moguće odrediti opseg mjesečnog izvještaja.");
    }

    std::ostringstream oznakaTok;
    oznakaTok << std::setw(2) << std::setfill('0') << mjesec << '.' << godina << '.';

    PeriodIzvjestaja period;
    period.jeMjesecni = true;
    period.dan = 0;
    period.mjesec = mjesec;
    period.godina = godina;
    period.brojDana = brojDanaUMjesecu(mjesec, godina);
    period.pocetak = pocetak;
    period.kraj = kraj;
    period.oznaka = oznakaTok.str();
    return period;
}

IzvjestajPrihoda UpravljanjeIzvjestajima::generisiIzvjestajPrihoda(
    const PeriodIzvjestaja& period,
    const std::filesystem::path& putanjaUplate,
    const std::filesystem::path& putanjaClanarine)
{
    IzvjestajPrihoda izvjestaj;

    std::vector<std::string> redoviUplata = SkladisteFajlova::procitajRedove(putanjaUplate);
    std::vector<Uplata> uplateUPeriodu;
    uplateUPeriodu.reserve(redoviUplata.size());

    for (const std::string& red : redoviUplata)
    {
        Uplata uplata = Uplata::izReda(red);
        if (jeUPeriodu(uplata.getVrijeme(), period))
        {
            uplateUPeriodu.push_back(uplata);
        }
    }

    if (uplateUPeriodu.empty())
    {
        return izvjestaj;
    }

    std::vector<std::string> redoviClanarina = SkladisteFajlova::procitajRedove(putanjaClanarine);
    std::unordered_map<int, Clanarina> clanarinePoId;
    clanarinePoId.reserve(redoviClanarina.size());

    for (const std::string& red : redoviClanarina)
    {
        Clanarina clanarina = Clanarina::izReda(red);
        clanarinePoId.emplace(clanarina.getId(), clanarina);
    }

    std::unordered_map<std::string, StavkaPrihodaPaketa> agregacija;
    for (const Uplata& uplata : uplateUPeriodu)
    {
        int paketId = 0;
        std::string nazivPaketa = "Nepoznat paket";
        std::string tipPaketa = "nepoznat";

        auto it = clanarinePoId.find(uplata.getClanarinaId());
        if (it != clanarinePoId.end())
        {
            paketId = it->second.getPaketId();
            nazivPaketa = it->second.getNazivPaketa();
            tipPaketa = it->second.getTip();
        }
        else if (!uplata.getOpis().empty())
        {
            nazivPaketa = uplata.getOpis();
        }

        std::string kljuc = std::to_string(paketId) + "|" + nazivPaketa + "|" + tipPaketa;
        StavkaPrihodaPaketa& stavka = agregacija[kljuc];
        if (stavka.brojUplata == 0)
        {
            stavka.paketId = paketId;
            stavka.nazivPaketa = nazivPaketa;
            stavka.tipPaketa = tipPaketa;
        }
        stavka.brojUplata += 1;
        stavka.ukupanIznos += uplata.getIznos();

        izvjestaj.ukupnoUplata += 1;
        izvjestaj.ukupanPrihod += uplata.getIznos();
    }

    izvjestaj.stavke.reserve(agregacija.size());
    for (const auto& par : agregacija)
    {
        izvjestaj.stavke.push_back(par.second);
    }

    std::sort(izvjestaj.stavke.begin(), izvjestaj.stavke.end(),
              [](const StavkaPrihodaPaketa& a, const StavkaPrihodaPaketa& b)
              {
                  if (a.ukupanIznos != b.ukupanIznos)
                  {
                      return a.ukupanIznos > b.ukupanIznos;
                  }
                  if (a.nazivPaketa != b.nazivPaketa)
                  {
                      return a.nazivPaketa < b.nazivPaketa;
                  }
                  return a.paketId < b.paketId;
              });

    return izvjestaj;
}

IzvjestajPosjecenosti UpravljanjeIzvjestajima::generisiIzvjestajPosjecenosti(
    const PeriodIzvjestaja& period,
    const std::filesystem::path& putanjaPosjete)
{
    IzvjestajPosjecenosti izvjestaj;
    izvjestaj.brojDana = period.brojDana > 0 ? period.brojDana : 1;

    std::vector<std::string> redoviPosjeta = SkladisteFajlova::procitajRedove(putanjaPosjete);
    for (const std::string& red : redoviPosjeta)
    {
        Posjeta posjeta = Posjeta::izReda(red);
        std::time_t ulazak = posjeta.getVrijemeUlaska();
        if (!jeUPeriodu(ulazak, period))
        {
            continue;
        }

        int sat = vrijeme::satUDanu(ulazak);
        if (sat >= 0 && sat < 24)
        {
            izvjestaj.ulasciPoSatu[static_cast<std::size_t>(sat)] += 1;
            izvjestaj.ukupnoUlazaka += 1;
        }
    }

    return izvjestaj;
}

IzvjestajPopunjenosti UpravljanjeIzvjestajima::generisiIzvjestajPopunjenosti(
    const PeriodIzvjestaja& period,
    const std::filesystem::path& putanjaTreninzi,
    const std::filesystem::path& putanjaPrijave)
{
    IzvjestajPopunjenosti izvjestaj;

    std::vector<std::string> redoviTreninga = SkladisteFajlova::procitajRedove(putanjaTreninzi);
    std::vector<GrupniTrening> aktivniTreninzi;
    aktivniTreninzi.reserve(redoviTreninga.size());

    std::unordered_map<int, int> brojPrijavljenihPoTreningu;
    for (const std::string& red : redoviTreninga)
    {
        GrupniTrening trening = GrupniTrening::izReda(red);
        if (trening.getStatus() == "otkazan")
        {
            continue;
        }
        if (!jeUPeriodu(trening.getDatumIVrijemePocetka(), period))
        {
            continue;
        }

        brojPrijavljenihPoTreningu.emplace(trening.getId(), 0);
        aktivniTreninzi.push_back(trening);
    }

    if (aktivniTreninzi.empty())
    {
        return izvjestaj;
    }

    std::vector<std::string> redoviPrijava = SkladisteFajlova::procitajRedove(putanjaPrijave);
    for (const std::string& red : redoviPrijava)
    {
        PrijavaGrupnog prijava = PrijavaGrupnog::izReda(red);
        if (prijava.getStatus() == "odjavljen")
        {
            continue;
        }

        auto it = brojPrijavljenihPoTreningu.find(prijava.getTreningId());
        if (it != brojPrijavljenihPoTreningu.end())
        {
            it->second += 1;
        }
    }

    izvjestaj.stavke.reserve(aktivniTreninzi.size());
    double zbirProcenata = 0.0;

    for (const GrupniTrening& trening : aktivniTreninzi)
    {
        int prijavljeni = brojPrijavljenihPoTreningu[trening.getId()];
        double procenat = trening.getMaxUcesnika() > 0
            ? (static_cast<double>(prijavljeni) / static_cast<double>(trening.getMaxUcesnika())) * 100.0
            : 0.0;

        StavkaPopunjenostiTreninga stavka;
        stavka.treningId = trening.getId();
        stavka.tipTreninga = trening.getTipTreninga();
        stavka.korisnickoImeTrenera = trening.getKorisnickoImeTrenera();
        stavka.datumIVrijemePocetka = trening.getDatumIVrijemePocetka();
        stavka.brojPrijavljenih = prijavljeni;
        stavka.maxUcesnika = trening.getMaxUcesnika();
        stavka.procenatPopunjenosti = procenat;

        zbirProcenata += procenat;
        izvjestaj.stavke.push_back(stavka);
    }

    std::sort(izvjestaj.stavke.begin(), izvjestaj.stavke.end(),
              [](const StavkaPopunjenostiTreninga& a, const StavkaPopunjenostiTreninga& b)
              {
                  if (a.datumIVrijemePocetka != b.datumIVrijemePocetka)
                  {
                      return a.datumIVrijemePocetka < b.datumIVrijemePocetka;
                  }
                  return a.treningId < b.treningId;
              });

    izvjestaj.prosjecnaPopunjenost = zbirProcenata / static_cast<double>(izvjestaj.stavke.size());
    return izvjestaj;
}

std::unordered_map<std::string, int> UpravljanjeIzvjestajima::prebrojOdrzanePersonalneTreningePoTreneru(
    const PeriodIzvjestaja& period,
    std::time_t referentnoVrijeme,
    const std::filesystem::path& putanjaZahtjeviPersonalnih,
    const std::filesystem::path& putanjaTerminiDostupnosti)
{
    std::unordered_map<std::string, int> personalniPoTreneru;

    std::vector<std::string> redoviZahtjeva = SkladisteFajlova::procitajRedove(putanjaZahtjeviPersonalnih);
    std::vector<ZahtjevPersonalnog> potvrdjeniZahtjevi;
    potvrdjeniZahtjevi.reserve(redoviZahtjeva.size());

    for (const std::string& red : redoviZahtjeva)
    {
        ZahtjevPersonalnog zahtjev = ZahtjevPersonalnog::izReda(red);
        if (zahtjev.getStatus() == "potvrdjen")
        {
            potvrdjeniZahtjevi.push_back(zahtjev);
        }
    }

    if (potvrdjeniZahtjevi.empty())
    {
        return personalniPoTreneru;
    }

    std::vector<std::string> redoviTermina = SkladisteFajlova::procitajRedove(putanjaTerminiDostupnosti);
    std::unordered_map<int, TerminDostupnosti> terminiPoId;
    terminiPoId.reserve(redoviTermina.size());

    for (const std::string& red : redoviTermina)
    {
        TerminDostupnosti termin = TerminDostupnosti::izReda(red);
        terminiPoId.emplace(termin.getId(), termin);
    }

    for (const ZahtjevPersonalnog& zahtjev : potvrdjeniZahtjevi)
    {
        auto it = terminiPoId.find(zahtjev.getTerminId());
        if (it == terminiPoId.end())
        {
            continue;
        }

        const TerminDostupnosti& termin = it->second;
        if (!jeUPeriodu(termin.getVrijemePocetka(), period))
        {
            continue;
        }

        if (termin.getVrijemeKraja() <= referentnoVrijeme)
        {
            personalniPoTreneru[zahtjev.getTrenerId()] += 1;
        }
    }

    return personalniPoTreneru;
}

IzvjestajTreningaPoTreneru UpravljanjeIzvjestajima::generisiIzvjestajTreningaPoTreneru(
    const PeriodIzvjestaja& period,
    const std::filesystem::path& putanjaTreninzi,
    const std::filesystem::path& putanjaZaposleni,
    const std::filesystem::path& putanjaZahtjeviPersonalnih,
    const std::filesystem::path& putanjaTerminiDostupnosti,
    std::optional<std::time_t> referentnoVrijeme)
{
    IzvjestajTreningaPoTreneru izvjestaj;
    std::time_t sada = referentnoVrijeme.value_or(vrijeme::trenutnoVrijeme());

    std::unordered_map<std::string, int> grupniPoTreneru;
    std::vector<std::string> redoviTreninga = SkladisteFajlova::procitajRedove(putanjaTreninzi);
    for (const std::string& red : redoviTreninga)
    {
        GrupniTrening trening = GrupniTrening::izReda(red);
        if (trening.getStatus() == "otkazan")
        {
            continue;
        }

        std::time_t pocetak = trening.getDatumIVrijemePocetka();
        if (!jeUPeriodu(pocetak, period))
        {
            continue;
        }

        std::time_t kraj = pocetak + static_cast<std::time_t>(trening.getTrajanjeMinuti()) * 60;
        bool zavrsen = (trening.getStatus() == "odrzan") || (kraj <= sada);
        if (!zavrsen)
        {
            continue;
        }

        // U slučaju zamjene, trening.getKorisnickoImeTrenera() već sadrži trenera koji ga je vodio.
        grupniPoTreneru[trening.getKorisnickoImeTrenera()] += 1;
    }

    std::unordered_map<std::string, int> personalniPoTreneru =
        UpravljanjeIzvjestajima::prebrojOdrzanePersonalneTreningePoTreneru(
            period,
            sada,
            putanjaZahtjeviPersonalnih,
            putanjaTerminiDostupnosti);

    std::unordered_set<std::string> treneri;
    for (const auto& par : grupniPoTreneru)
    {
        if (par.second > 0)
        {
            treneri.insert(par.first);
        }
    }
    for (const auto& par : personalniPoTreneru)
    {
        if (par.second > 0)
        {
            treneri.insert(par.first);
        }
    }

    if (treneri.empty())
    {
        return izvjestaj;
    }

    std::unordered_map<std::string, Zaposleni> zaposleniPoImenu;
    std::vector<std::string> redoviZaposlenih = SkladisteFajlova::procitajRedove(putanjaZaposleni);
    zaposleniPoImenu.reserve(redoviZaposlenih.size());
    for (const std::string& red : redoviZaposlenih)
    {
        Zaposleni zaposleni = Zaposleni::izReda(red);
        zaposleniPoImenu.emplace(zaposleni.getKorisnickoIme(), zaposleni);
    }

    izvjestaj.stavke.reserve(treneri.size());
    for (const std::string& korisnickoIme : treneri)
    {
        int brojGrupnih = 0;
        auto itGrupni = grupniPoTreneru.find(korisnickoIme);
        if (itGrupni != grupniPoTreneru.end())
        {
            brojGrupnih = itGrupni->second;
        }

        int brojPersonalnih = 0;
        auto itPersonalni = personalniPoTreneru.find(korisnickoIme);
        if (itPersonalni != personalniPoTreneru.end())
        {
            brojPersonalnih = itPersonalni->second;
        }

        StavkaTreningaTrenera stavka;
        stavka.korisnickoImeTrenera = korisnickoIme;
        auto itZaposleni = zaposleniPoImenu.find(korisnickoIme);
        if (itZaposleni != zaposleniPoImenu.end())
        {
            stavka.imeIPrezime = itZaposleni->second.getIme() + " " + itZaposleni->second.getPrezime();
        }
        stavka.brojGrupnih = brojGrupnih;
        stavka.brojPersonalnih = brojPersonalnih;
        stavka.ukupno = brojGrupnih + brojPersonalnih;

        izvjestaj.ukupnoGrupnih += brojGrupnih;
        izvjestaj.ukupnoPersonalnih += brojPersonalnih;
        izvjestaj.ukupnoSvih += stavka.ukupno;
        izvjestaj.stavke.push_back(stavka);
    }

    std::sort(izvjestaj.stavke.begin(), izvjestaj.stavke.end(),
              [](const StavkaTreningaTrenera& a, const StavkaTreningaTrenera& b)
              {
                  if (a.ukupno != b.ukupno)
                  {
                      return a.ukupno > b.ukupno;
                  }
                  return a.korisnickoImeTrenera < b.korisnickoImeTrenera;
              });

    return izvjestaj;
}

void UpravljanjeIzvjestajima::prikaziMeniUprave(
    const std::filesystem::path& putanjaUplate,
    const std::filesystem::path& putanjaClanarine,
    const std::filesystem::path& putanjaPosjete,
    const std::filesystem::path& putanjaTreninzi,
    const std::filesystem::path& putanjaPrijave,
    const std::filesystem::path& putanjaZaposleni,
    const std::filesystem::path& putanjaZahtjeviPersonalnih,
    const std::filesystem::path& putanjaTerminiDostupnosti)
{
    while (true)
    {
        int izbor = unos::prikaziMeni(
            "Izvještaji i statistika",
            {"Prihodi po vrstama paketa",
             "Posjećenost po satima u toku dana",
             "Popunjenost grupnih treninga",
             "Broj održanih treninga po treneru"},
            "Povratak");

        if (izbor == 0)
        {
            break;
        }

        std::optional<PeriodIzvjestaja> period = izaberiPeriodIzvjestaja();
        if (!period.has_value())
        {
            continue;
        }

        dogadjaji::obradiVremenskeDogadjaje();

        if (izbor == 1)
        {
            IzvjestajPrihoda izvjestaj = UpravljanjeIzvjestajima::generisiIzvjestajPrihoda(
                period.value(), putanjaUplate, putanjaClanarine);
            prikaziIzvjestajPrihoda(period.value(), izvjestaj);
        }
        else if (izbor == 2)
        {
            IzvjestajPosjecenosti izvjestaj = UpravljanjeIzvjestajima::generisiIzvjestajPosjecenosti(
                period.value(), putanjaPosjete);
            prikaziIzvjestajPosjecenosti(period.value(), izvjestaj);
        }
        else if (izbor == 3)
        {
            IzvjestajPopunjenosti izvjestaj = UpravljanjeIzvjestajima::generisiIzvjestajPopunjenosti(
                period.value(), putanjaTreninzi, putanjaPrijave);
            prikaziIzvjestajPopunjenosti(period.value(), izvjestaj);
        }
        else if (izbor == 4)
        {
            IzvjestajTreningaPoTreneru izvjestaj = UpravljanjeIzvjestajima::generisiIzvjestajTreningaPoTreneru(
                period.value(),
                putanjaTreninzi,
                putanjaZaposleni,
                putanjaZahtjeviPersonalnih,
                putanjaTerminiDostupnosti);
            prikaziIzvjestajTreningaPoTreneru(period.value(), izvjestaj);
        }

        unos::pauziraj();
        unos::ocistiEkran();
    }
}
