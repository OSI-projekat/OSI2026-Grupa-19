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
#include <iostream>
#include <optional>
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

    std::vector<Uplata> ucitajUplate(const std::filesystem::path& putanja)
    {
        std::vector<Uplata> uplate;
        for (const std::string& red : SkladisteFajlova::procitajRedove(putanja))
        {
            uplate.push_back(Uplata::izReda(red));
        }
        return uplate;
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
        if (clanarina.getTip() == "trajanje")
        {
            return clanarina.getDatumIsteka() >= vrijeme::trenutnoVrijeme();
        }
        if (clanarina.getTip() == "dolasci")
        {
            return clanarina.getPreostaloDolasaka() > 0;
        }
        return clanarina.getPreostaloTermina() > 0;
    }

    std::optional<Clanarina> najnovijaAktivnaClanarina(
        const std::vector<Clanarina>& clanarine,
        int clanId,
        int paketId)
    {
        std::optional<Clanarina> rezultat;
        for (const Clanarina& clanarina : clanarine)
        {
            if (clanarina.getClanId() == clanId &&
                (paketId == 0 || clanarina.getPaketId() == paketId) &&
                clanarinaJeAktivna(clanarina))
            {
                if (!rezultat.has_value() ||
                    clanarina.getId() > rezultat->getId())
                {
                    rezultat = clanarina;
                }
            }
        }
        return rezultat;
    }

    int generisiNoviId(const std::vector<Clanarina>& clanarine)
    {
        int najveci = 0;
        for (const Clanarina& clanarina : clanarine)
        {
            if (clanarina.getId() > najveci)
            {
                najveci = clanarina.getId();
            }
        }
        return najveci + 1;
    }

    int generisiNoviId(const std::vector<Uplata>& uplate)
    {
        int najveci = 0;
        for (const Uplata& uplata : uplate)
        {
            if (uplata.getId() > najveci)
            {
                najveci = uplata.getId();
            }
        }
        return najveci + 1;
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
            if (clanarina.getClanId() == clan.getId() && clanarinaJeAktivna(clanarina))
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
                std::cout << "Racun je uspjesno sacuvan: " << putanja.string() << "\n";
                return true;
            }

            std::cout << "Greska pri upisu racuna. Uplata nije duplirana.\n";
            int izbor = unos::prikaziMeni(
                "Sta zelite uraditi?",
                {"Ponoviti generisanje racuna"},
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
        std::cout << "Greska: izabrani clan nije aktivan.\n";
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
                         std::to_string(static_cast<int>(paket.getCijena())) + " KM");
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

    int formatIzbor = unos::prikaziMeni(
        "Format racuna",
        {"TXT", "PDF"},
        "Povratak");
    if (formatIzbor == 0)
    {
        return;
    }
    std::string format = formatIzbor == 1 ? "txt" : "pdf";

    std::vector<Clanarina> clanarine = ucitajClanarine(putanjaClanarine);
    std::vector<Uplata> uplate = ucitajUplate(putanjaUplate);
    std::time_t danas = vrijeme::trenutnoVrijeme();
    std::time_t pocetak = danas;
    std::time_t kraj = 0;
    int preostaloDolasaka = 0;
    int preostaloTermina = 0;
    bool aktivna = true;

    std::optional<Clanarina> postojeca;
    if (paket.getTip() == "trajanje")
    {
        postojeca = najnovijaAktivnaClanarina(clanarine, clan->getId(), paket.getId());
        if (postojeca.has_value())
        {
            pocetak = postojeca->getDatumIsteka();
            kraj = vrijeme::dodajDane(pocetak, paket.getKolicina());
        }
        else
        {
            kraj = vrijeme::dodajDane(pocetak, paket.getKolicina());
        }
    }
    else if (paket.getTip() == "dolasci")
    {
        postojeca = najnovijaAktivnaClanarina(clanarine, clan->getId(), paket.getId());
        if (postojeca.has_value())
        {
            pocetak = danas;
            preostaloDolasaka = paket.getKolicina();
            aktivna = false;
        }
        else
        {
            preostaloDolasaka = paket.getKolicina();
        }
    }
    else
    {
        postojeca = std::nullopt;
        for (const Clanarina& clanarina : clanarine)
        {
            if (clanarina.getClanId() == clan->getId() &&
                clanarina.getPaketId() == paket.getId() &&
                clanarina.getKorisnickoImeTrenera() == trener.value() &&
                clanarinaJeAktivna(clanarina))
            {
                postojeca = clanarina;
                break;
            }
        }
        if (postojeca.has_value())
        {
            preostaloTermina = postojeca->getPreostaloTermina() + paket.getKolicina();
        }
        else
        {
            preostaloTermina = paket.getKolicina();
        }
    }

    Clanarina nova;
    if (paket.getTip() == "trajanje" && postojeca.has_value())
    {
        nova = postojeca.value();
        nova.setDatumIsteka(kraj);
        nova.setAktivna(true);

        SkladisteFajlova::izmijeniRedove(putanjaClanarine, [&](std::vector<std::string>& redovi)
        {
            for (std::string& red : redovi)
            {
                Clanarina clanarina = Clanarina::izReda(red);
                if (clanarina.getId() == nova.getId())
                {
                    red = nova.uRed();
                    break;
                }
            }
        });
    }
    else if (paket.getTip() == "personalni" && postojeca.has_value())
    {
        nova = postojeca.value();
        nova.setPreostaloTermina(preostaloTermina);
        nova.setAktivna(true);

        SkladisteFajlova::izmijeniRedove(putanjaClanarine, [&](std::vector<std::string>& redovi)
        {
            for (std::string& red : redovi)
            {
                Clanarina clanarina = Clanarina::izReda(red);
                if (clanarina.getId() == nova.getId())
                {
                    red = nova.uRed();
                    break;
                }
            }
        });
    }
    else
    {
        int clanarinaId = generisiNoviId(clanarine);
        nova = Clanarina(
            clanarinaId,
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
            preostaloDolasaka,
            preostaloTermina,
            trener.value_or(""),
            aktivna);

        SkladisteFajlova::izmijeniRedove(putanjaClanarine, [&](std::vector<std::string>& redovi)
        {
            redovi.push_back(nova.uRed());
        });
    }

    int uplataId = generisiNoviId(uplate);
    Uplata uplata(
        uplataId,
        nova.getId(),
        clan->getId(),
        paket.getCijena(),
        std::time(nullptr),
        "Kupovina paketa: " + paket.getNaziv());

    SkladisteFajlova::izmijeniRedove(putanjaUplate, [&](std::vector<std::string>& redovi)
    {
        redovi.push_back(uplata.uRed());
    });

    generisiRacunSaPonovnimPokusajem(uplata, clan.value(), nova, format);
}

void UpravljanjeUplatama::prebaciPreostaleTermine(
    const std::string& stariTrener,
    const std::filesystem::path& putanjaClanarine,
    const std::filesystem::path& putanjaNalozi,
    const std::filesystem::path& putanjaZaposleni)
{
    (void)putanjaZaposleni;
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
        std::cout << "Preostali personalni termini su prebaceni kod trenera '"
                  << noviTrener.value() << "' bez nove uplate.\n";
    }
}

void UpravljanjeUplatama::prikaziPrebacivanjePreostalihTermina(
    const std::filesystem::path& putanjaClanarine,
    const std::filesystem::path& putanjaNalozi,
    const std::filesystem::path& putanjaZaposleni)
{
    std::vector<std::string> treneri;
    for (const Clanarina& clanarina : ucitajClanarine(putanjaClanarine))
    {
        if (clanarina.getTip() == "personalni" &&
            clanarina.getPreostaloTermina() > 0 &&
            clanarinaJeAktivna(clanarina))
        {
            const std::string& stariTrener = clanarina.getKorisnickoImeTrenera();
            if (std::find(treneri.begin(), treneri.end(), stariTrener) == treneri.end())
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

    prebaciPreostaleTermine(
        treneri[static_cast<std::size_t>(izbor - 1)],
        putanjaClanarine,
        putanjaNalozi,
        putanjaZaposleni);
}
