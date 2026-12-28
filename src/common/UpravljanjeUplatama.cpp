#include "UpravljanjeUplatama.h"
#include "Clanarina.h"
#include "KorisnickiNalog.h"
#include "Paket.h"
#include "Racun.h"
#include "SkladisteFajlova.h"
#include "Unos.h"
#include "UpravljanjeClanovima.h"
#include "UpravljanjeNalozima.h"
#include "UpravljanjePaketima.h"
#include "UpravljanjeZaposlenima.h"
#include "Uplata.h"
#include "Vrijeme.h"

#include <algorithm>
#include <cctype>
#include <iomanip>
#include <iostream>
#include <optional>
#include <sstream>
#include <vector>

namespace
{
    std::vector<Clanarina> ucitajClanarine(const std::filesystem::path& putanja)
    {
        std::vector<Clanarina> clanarine;
        for (const std::string& red : SkladisteFajlova::procitajRedove(putanja))
        {
            clanarine.push_back(Clanarina::izReda(red));
        }
        return clanarine;
    }

    std::string uMalaSlova(const std::string& tekst)
    {
        std::string rezultat = tekst;
        std::transform(rezultat.begin(), rezultat.end(), rezultat.begin(), [](unsigned char znak)
        {
            return static_cast<char>(std::tolower(znak));
        });
        return rezultat;
    }

    bool sadrzi(const std::string& tekst, const std::string& pojam)
    {
        return uMalaSlova(tekst).find(uMalaSlova(pojam)) != std::string::npos;
    }

    std::string formatirajCijenu(double cijena)
    {
        std::ostringstream tok;
        tok << std::fixed << std::setprecision(2) << cijena;
        return tok.str();
    }

    std::vector<Clan> pretraziClanove(const std::vector<Clan>& clanovi,
                                      int kriterijum,
                                      const std::string& pojam)
    {
        std::vector<Clan> rezultat;
        for (const Clan& clan : clanovi)
        {
            bool poklapanje = false;
            if (kriterijum == 1)
            {
                poklapanje = sadrzi(clan.getIme(), pojam) ||
                             sadrzi(clan.getPrezime(), pojam) ||
                             sadrzi(clan.getIme() + " " + clan.getPrezime(), pojam);
            }
            else if (kriterijum == 2)
            {
                poklapanje = sadrzi(clan.getKorisnickoIme(), pojam);
            }
            else if (kriterijum == 3)
            {
                poklapanje = sadrzi(clan.getBrojKartice(), pojam);
            }
            if (poklapanje)
            {
                rezultat.push_back(clan);
            }
        }
        return rezultat;
    }

    std::optional<Clan> izaberiClana(const std::filesystem::path& putanjaClanovi,
                                     const std::filesystem::path& putanjaNalozi)
    {
        while (true)
        {
            int kriterijum = unos::prikaziMeni(
                "Pretraga člana za uplatu",
                {
                    "Po imenu i/ili prezimenu",
                    "Po korisničkom imenu",
                    "Po broju članske kartice"
                },
                "Povratak");
            if (kriterijum == 0)
            {
                return std::nullopt;
            }

            std::string pojam = unos::unesiTekst("Unesite pojam za pretragu (0 za povratak): ");
            if (pojam == "0")
            {
                continue;
            }

            std::vector<Clan> clanovi = UpravljanjeClanovima::ucitajClanove(putanjaClanovi);
            std::vector<Clan> rezultati = pretraziClanove(clanovi, kriterijum, pojam);
            if (rezultati.empty())
            {
                std::cout << "Greška: nije pronađen nijedan član.\n";
                int izbor = unos::prikaziMeni(
                    "Šta želite uraditi?",
                    {"Ponovna pretraga", "Registracija novog člana"},
                    "Povratak");
                if (izbor == 2)
                {
                    UpravljanjeClanovima::registrujNovogClana(putanjaClanovi, putanjaNalozi);
                    continue;
                }
                if (izbor == 0)
                {
                    return std::nullopt;
                }
                continue;
            }

            std::cout << "\n--- Pronađeni članovi ---\n";
            for (std::size_t i = 0; i < rezultati.size(); ++i)
            {
                const Clan& clan = rezultati[i];
                std::cout << "  " << (i + 1) << ". " << clan.getBrojKartice()
                          << " | " << clan.getIme() << " " << clan.getPrezime()
                          << " | " << clan.getKorisnickoIme()
                          << " | Status: " << clan.getStatusAktivnosti() << "\n";
            }

            int izbor = unos::unesiCijeliBroj(
                "Izaberite člana (0 za povratak): ",
                0,
                static_cast<int>(rezultati.size()));
            if (izbor == 0)
            {
                continue;
            }
            return rezultati[static_cast<std::size_t>(izbor - 1)];
        }
    }

    bool clanarinaJeAktivna(const Clanarina& clanarina)
    {
        if (!clanarina.jeAktivna())
        {
            return false;
        }
        const std::time_t sada = vrijeme::trenutnoVrijeme();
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

    std::vector<KorisnickiNalog> ucitajAktivneTrenere(const std::filesystem::path& putanjaNalozi)
    {
        std::vector<KorisnickiNalog> treneri;
        for (const KorisnickiNalog& nalog : UpravljanjeNalozima::ucitajNaloge(putanjaNalozi))
        {
            if (nalog.getUloga() == "trener" &&
                nalog.getStatusAktivnosti() == "aktivan")
            {
                treneri.push_back(nalog);
            }
        }
        return treneri;
    }

    std::optional<std::string> izaberiAktivnogTrenera(
        const std::filesystem::path& putanjaNalozi)
    {
        std::vector<KorisnickiNalog> treneri = ucitajAktivneTrenere(putanjaNalozi);
        if (treneri.empty())
        {
            std::cout << "Nema aktivnih trenera.\n";
            return std::nullopt;
        }

        std::vector<std::string> opcije;
        for (const KorisnickiNalog& trener : treneri)
        {
            opcije.push_back(trener.getKorisnickoIme());
        }

        int izbor = unos::prikaziMeni("Izaberite aktivnog trenera", opcije, "Povratak");
        if (izbor == 0)
        {
            return std::nullopt;
        }
        return treneri[static_cast<std::size_t>(izbor - 1)].getKorisnickoIme();
    }

    void prikaziAktivnePakete(const std::filesystem::path& putanjaPaketi)
    {
        std::vector<Paket> paketi = UpravljanjePaketima::ucitajAktivnePakete(putanjaPaketi);
        std::cout << "\n--- Aktivni paketi ---\n";
        if (paketi.empty())
        {
            std::cout << "Nema aktivnih paketa.\n";
        }
        for (const Paket& paket : paketi)
        {
            std::string kolicinaOpis = std::to_string(paket.getKolicina());
            if (paket.getTip() == "trajanje")
            {
                kolicinaOpis += " dana";
            }
            else if (paket.getTip() == "dolasci")
            {
                kolicinaOpis += " dolazaka";
            }
            else
            {
                kolicinaOpis += " termina";
            }
            std::cout << paket.getId() << ". " << paket.getNaziv()
                      << " | " << paket.getCijena() << " KM"
                      << " | " << kolicinaOpis
                      << " | " << paket.getSatOd() << "-" << paket.getSatDo() << " h"
                      << " | Grupni treninzi: " << (paket.imaGrupneTreninge() ? "da" : "ne")
                      << "\n";
        }
    }

    void prikaziStatusClanarina(const Clan& clan,
                                const std::filesystem::path& putanjaClanarine)
    {
        std::cout << "\n--- Trenutni status člana ---\n";
        std::cout << clan.getIme() << " " << clan.getPrezime()
                  << " | Kartica: " << clan.getBrojKartice()
                  << " | Status: " << clan.getStatusAktivnosti() << "\n";

        bool imaAktivnu = false;
        for (const Clanarina& clanarina : ucitajClanarine(putanjaClanarine))
        {
        if (clanarina.getClanId() == clan.getId() && clanarina.getStatus() == "zamrznuta")
            {
                imaAktivnu = true;
                std::cout << "Zamrznuta: " << clanarina.getNazivPaketa()
                          << " | ponovo važi od " << vrijeme::formatirajDatum(clanarina.getKrajZamrzavanja()) << "\n";
                continue;
            }
            if (clanarina.getClanId() != clan.getId() ||
                (clanarina.getStatus() != "ceka" && !clanarinaJeAktivna(clanarina)))
            {
                continue;
            }

            if (clanarina.getStatus() == "ceka")
            {
                std::cout << "Na čekanju: " << clanarina.getNazivPaketa();
                if (clanarina.getTip() == "dolasci")
                {
                    std::cout << " | dolazaka: " << clanarina.getPreostaloDolasaka();
                }
                else if (clanarina.getTip() == "trajanje")
                {
                    std::cout << " | važi do " << vrijeme::formatirajDatum(clanarina.getDatumIsteka());
                }
                else
                {
                    std::cout << " | trener: " << clanarina.getKorisnickoImeTrenera()
                              << " | termina: " << clanarina.getPreostaloTermina();
                }
                std::cout << "\n";
                continue;
            }

            if (clanarinaJeAktivna(clanarina))
            {
                imaAktivnu = true;
                std::cout << "Aktivna: " << clanarina.getNazivPaketa();
                if (clanarina.getTip() == "trajanje")
                {
                    std::cout << " | važi do " << vrijeme::formatirajDatum(clanarina.getDatumIsteka());
                }
                else if (clanarina.getTip() == "dolasci")
                {
                    std::cout << " | preostalo dolazaka: " << clanarina.getPreostaloDolasaka();
                }
                else
                {
                    std::cout << " | trener: " << clanarina.getKorisnickoImeTrenera()
                              << " | preostalo termina: " << clanarina.getPreostaloTermina();
                }
                std::cout << "\n";
            }
        }

        
        if (!imaAktivnu)
        {
            std::cout << "Nema aktivne članarine.\n";
        }
    }

    bool generisiRacunSaPonovnimPokusajem(const Uplata& uplata,
                                          const Clan& clan,
                                          const Clanarina& clanarina,
                                          const std::string& format)
    {
        while (true)
        {
            std::filesystem::path putanja;
            if (Racun::generisi(uplata, clan, clanarina, format, putanja))
            {
                std::cout << "Račun je uspješno sačuvan: " << putanja.string() << "\n";
                return true;
            }

            std::cout << "Greška pri upisu računa. Uplata nije duplirana.\n";
            int izbor = unos::prikaziMeni(
                "Šta želite uraditi?",
                {"Ponoviti generisanje računa"},
                "Odustati");
            if (izbor == 0)
            {
                return false;
            }
        }
    }
}

void UpravljanjeUplatama::evidentirajUplatu(
    const std::filesystem::path& putanjaClanovi,
    const std::filesystem::path& putanjaPaketi,
    const std::filesystem::path& putanjaClanarine,
    const std::filesystem::path& putanjaUplate,
    const std::filesystem::path& putanjaNalozi,
    const std::filesystem::path& putanjaZaposleni)
{
    (void)putanjaZaposleni;
    std::optional<Clan> clan = izaberiClana(putanjaClanovi, putanjaNalozi);
    if (!clan.has_value())
    {
        return;
    }

    if (clan->getStatusAktivnosti() != "aktivan")
    {
        std::cout << "Greška: izabrani član nije aktivan.\n";
        return;
    }

    prikaziStatusClanarina(clan.value(), putanjaClanarine);
    prikaziAktivnePakete(putanjaPaketi);

    std::vector<Paket> paketi = UpravljanjePaketima::ucitajAktivnePakete(putanjaPaketi);
    if (paketi.empty())
    {
        std::cout << "Nema aktivnih paketa za uplatu.\n";
        return;
    }

    std::vector<std::string> opcije;
    for (const Paket& paket : paketi)
    {
        opcije.push_back(paket.getNaziv() + " - " +
                         formatirajCijenu(paket.getCijena()) + " KM");
    }
    int izborPaketa = unos::prikaziMeni("Izaberite paket", opcije, "Povratak");
    if (izborPaketa == 0)
    {
        return;
    }
    Paket paket = paketi[static_cast<std::size_t>(izborPaketa - 1)];

    std::optional<std::string> trener;
    if (paket.getTip() == "personalni")
    {
        trener = izaberiAktivnogTrenera(putanjaNalozi);
        if (!trener.has_value())
        {
            return;
        }
    }

    std::time_t trazeniPocetak = 0;
    while (true)
    {
        trazeniPocetak = unos::unesiDatum("Datum početka članarine (DD.MM.GGGG.): ");
        const std::time_t sada = vrijeme::trenutnoVrijeme();
        if (trazeniPocetak >= sada || vrijeme::istiDan(trazeniPocetak, sada))
        {
            break;
        }
        std::cout << "Greška: datum početka članarine ne može biti u prošlosti.\n";
    }
    int formatIzbor = unos::prikaziMeni(
        "Format računa",
        {"TXT", "PDF"},
        "Povratak");
    if (formatIzbor == 0)
    {
        return;
    }
    std::string format = formatIzbor == 1 ? "txt" : "pdf";

    std::cout << "\nPotvrda uplate\n"
              << "Član: " << clan->getIme() << " " << clan->getPrezime() << "\n"
              << "Paket: " << paket.getNaziv() << "\n"
              << "Cijena: " << formatirajCijenu(paket.getCijena()) << " KM\n"
              << "Željeni početak: " << vrijeme::formatirajDatum(trazeniPocetak) << "\n";
    if (trener.has_value())
    {
        std::cout << "Trener: " << trener.value() << "\n";
    }
    if (unos::prikaziMeni("Potvrda uplate", {"Potvrdi uplatu"}, "Odustani") == 0)
    {
        std::cout << "Uplata je otkazana.\n";
        return;
    }

    Clanarina nova;
    SkladisteFajlova::izmijeniRedove(putanjaClanarine, [&](std::vector<std::string>& redovi)
    {
        int najveciId = 0;
        std::optional<Clanarina> prethodnaClanarina;
        for (const std::string& red : redovi)
        {
            Clanarina postojeca = Clanarina::izReda(red);
            najveciId = std::max(najveciId, postojeca.getId());
            const std::time_t sada = vrijeme::trenutnoVrijeme();
            const bool buducaAktivnaClanarina =
                postojeca.getStatus() == "aktivan" &&
                postojeca.getDatumPocetka() > sada &&
                !vrijeme::istiDan(postojeca.getDatumPocetka(), sada);
            const bool jeAktivnaIliNaCekanju =
                postojeca.getStatus() == "ceka" ||postojeca.getStatus() == "zamrznuta" ||
                buducaAktivnaClanarina ||
                clanarinaJeAktivna(postojeca);
            if (paket.getTip() == "personalni" ||
                postojeca.getClanId() != clan->getId() ||
                !jeAktivnaIliNaCekanju ||
                postojeca.getTip() == "personalni")
            {
                continue;
            }

            if (!prethodnaClanarina.has_value() ||
                (postojeca.getTip() == "dolasci" &&
                 prethodnaClanarina->getTip() != "dolasci") ||
                postojeca.getId() > prethodnaClanarina->getId())
            {
                prethodnaClanarina = postojeca;
            }
        }

        std::time_t pocetak = trazeniPocetak;
        std::time_t kraj = 0;
        std::string status = "aktivan";
        if (prethodnaClanarina.has_value())
        {
            status = "ceka";
            if (prethodnaClanarina->getTip() == "trajanje")
            {
                pocetak = prethodnaClanarina->getDatumIsteka();
            }
        }

        if (paket.getTip() == "trajanje")
        {
            kraj = vrijeme::dodajDane(pocetak, paket.getKolicina());
        }

        nova = Clanarina(
            najveciId + 1,
            clan->getId(),
            paket.getId(),
            paket.getNaziv(),
            paket.getCijena(),
            paket.getTip(),
            paket.getKolicina(),
            paket.getSatOd(),
            paket.getSatDo(),
            paket.imaGrupneTreninge(),
            pocetak,
            kraj,
            paket.getTip() == "dolasci" ? paket.getKolicina() : 0,
            paket.getTip() == "personalni" ? paket.getKolicina() : 0,
            trener.value_or(""),
            status);
        redovi.push_back(nova.uRed());
    });

    Uplata uplata;
    std::time_t vrijemeUplate = vrijeme::trenutnoVrijeme();
    SkladisteFajlova::izmijeniRedove(putanjaUplate, [&](std::vector<std::string>& redovi)
    {
        int najveciId = 0;
        for (const std::string& red : redovi)
        {
            najveciId = std::max(najveciId, Uplata::izReda(red).getId());
        }
        uplata = Uplata(
            najveciId + 1,
            nova.getId(),
            clan->getId(),
            paket.getCijena(),
            vrijemeUplate,
            "Kupovina paketa: " + paket.getNaziv());
        redovi.push_back(uplata.uRed());
    });

    if (nova.getStatus() == "ceka")
    {
        std::cout << "Članarina je evidentirana sa statusom „čeka” do aktiviranja prethodne članarine.\n";
    }

    generisiRacunSaPonovnimPokusajem(uplata, clan.value(), nova, format);
}

void UpravljanjeUplatama::prebaciPreostaleTermine(
    const std::string& stariTrener,
    int clanId,
    const std::filesystem::path& putanjaClanarine,
    const std::filesystem::path& putanjaNalozi,
    const std::filesystem::path& putanjaZaposleni)
{
    (void)putanjaZaposleni;
    bool stariTrenerDeaktiviran = false;
    for (const KorisnickiNalog& nalog : UpravljanjeNalozima::ucitajNaloge(putanjaNalozi))
    {
        if (nalog.getKorisnickoIme() == stariTrener &&
            nalog.getUloga() == "trener" &&
            nalog.getStatusAktivnosti() == "neaktivan")
        {
            stariTrenerDeaktiviran = true;
            break;
        }
    }
    if (!stariTrenerDeaktiviran)
    {
        std::cout << "Greška: termini se mogu prebaciti samo od deaktiviranog trenera.\n";
        return;
    }

    std::optional<std::string> noviTrener =
        izaberiAktivnogTrenera(putanjaNalozi);
    if (!noviTrener.has_value() || noviTrener.value() == stariTrener)
    {
        if (noviTrener.has_value())
        {
            std::cout << "Greška: izabrani trener je isti kao deaktivirani trener.\n";
        }
        return;
    }

    int brojPrebacenih = 0;
    SkladisteFajlova::izmijeniRedove(putanjaClanarine, [&](std::vector<std::string>& redovi)
    {
        for (std::string& red : redovi)
        {
            Clanarina clanarina = Clanarina::izReda(red);
            if (clanarina.getTip() == "personalni" &&
                clanarina.getClanId() == clanId &&
                clanarina.getKorisnickoImeTrenera() == stariTrener &&
                clanarina.getPreostaloTermina() > 0 &&
                clanarinaJeAktivna(clanarina))
            {
                clanarina.setKorisnickoImeTrenera(noviTrener.value());
                red = clanarina.uRed();
                ++brojPrebacenih;
            }
        }
    });

    if (brojPrebacenih == 0)
    {
        std::cout << "Nema preostalih personalnih termina za prebacivanje.\n";
    }
    else
    {
        std::cout << "Preostali personalni termini su prebačeni kod trenera '"
                  << noviTrener.value() << "' bez nove uplate.\n";
    }
}

void UpravljanjeUplatama::prikaziPrebacivanjePreostalihTermina(
    const std::filesystem::path& putanjaClanarine,
    const std::filesystem::path& putanjaNalozi,
    const std::filesystem::path& putanjaZaposleni)
{
    std::vector<std::string> treneri;
    std::vector<KorisnickiNalog> nalozi = UpravljanjeNalozima::ucitajNaloge(putanjaNalozi);
    for (const Clanarina& clanarina : ucitajClanarine(putanjaClanarine))
    {
        if (clanarina.getTip() == "personalni" &&
            clanarina.getPreostaloTermina() > 0 &&
            clanarinaJeAktivna(clanarina))
        {
            const std::string& stariTrener = clanarina.getKorisnickoImeTrenera();
            bool trenerDeaktiviran = false;
            for (const KorisnickiNalog& nalog : nalozi)
            {
                if (nalog.getKorisnickoIme() == stariTrener &&
                    nalog.getUloga() == "trener" &&
                    nalog.getStatusAktivnosti() == "neaktivan")
                {
                    trenerDeaktiviran = true;
                    break;
                }
            }
            if (trenerDeaktiviran &&
                std::find(treneri.begin(), treneri.end(), stariTrener) == treneri.end())
            {
                treneri.push_back(stariTrener);
            }
        }
    }

    if (treneri.empty())
    {
        std::cout << "Nema preostalih personalnih termina za prebacivanje.\n";
        return;
    }

    int izbor = unos::prikaziMeni(
        "Prebacivanje preostalih personalnih termina",
        treneri,
        "Povratak");
    if (izbor == 0)
    {
        return;
    }

    const std::string& stariTrener = treneri[static_cast<std::size_t>(izbor - 1)];
    std::vector<Clan> clanovi = UpravljanjeClanovima::ucitajClanove();
    std::vector<Clan> kandidati;
    for (const Clanarina& clanarina : ucitajClanarine(putanjaClanarine))
    {
        if (clanarina.getTip() != "personalni" ||
            clanarina.getKorisnickoImeTrenera() != stariTrener ||
            clanarina.getPreostaloTermina() <= 0 ||
            !clanarinaJeAktivna(clanarina))
        {
            continue;
        }
        for (const Clan& clan : clanovi)
        {
            if (clan.getId() == clanarina.getClanId() &&
                std::find_if(kandidati.begin(), kandidati.end(), [&](const Clan& postojeci)
                {
                    return postojeci.getId() == clan.getId();
                }) == kandidati.end())
            {
                kandidati.push_back(clan);
                break;
            }
        }
    }

    if (kandidati.empty())
    {
        std::cout << "Nema članova sa preostalim terminima kod ovog trenera.\n";
        return;
    }

    std::vector<std::string> opcijeClanova;
    for (const Clan& clan : kandidati)
    {
        opcijeClanova.push_back(clan.getBrojKartice() + " | " +
                                clan.getIme() + " " + clan.getPrezime());
    }
    int izborClana = unos::prikaziMeni(
        "Izaberite člana čije termine prebacujete",
        opcijeClanova,
        "Povratak");
    if (izborClana == 0)
    {
        return;
    }

    prebaciPreostaleTermine(
        stariTrener,
        kandidati[static_cast<std::size_t>(izborClana - 1)].getId(),
        putanjaClanarine,
        putanjaNalozi,
        putanjaZaposleni);
}
