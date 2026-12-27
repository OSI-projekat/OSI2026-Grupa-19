#include "UpravljanjeClanovima.h"
#include "KorisnickiNalog.h"
#include "Lozinka.h"
#include "SkladisteFajlova.h"
#include "Unos.h"
#include "UpravljanjeNalozima.h"

#include <algorithm>
#include <cctype>
#include <iomanip>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

namespace
{
    bool korisnickoImePostojiUSistemu(const std::string& korisnickoIme,
                                      const std::filesystem::path& putanjaClanovi,
                                      const std::filesystem::path& putanjaNalozi)
    {
        std::vector<KorisnickiNalog> nalozi = UpravljanjeNalozima::ucitajNaloge(putanjaNalozi);
        for (const KorisnickiNalog& nalog : nalozi)
        {
            if (nalog.getKorisnickoIme() == korisnickoIme)
            {
                return true;
            }
        }

        std::vector<Clan> clanovi = UpravljanjeClanovima::ucitajClanove(putanjaClanovi);
        for (const Clan& clan : clanovi)
        {
            if (clan.getKorisnickoIme() == korisnickoIme)
            {
                return true;
            }
        }

        return false;
    }

    std::string unesiValidnuLozinkuSaPotvrdom()
    {
        while (true)
        {
            std::string novaLozinka = unos::unesiLozinku("Unesite lozinku: ");
            if (!lozinka::jeIspravna(novaLozinka))
            {
                std::cout << "Greška: lozinka mora imati najmanje 8 karaktera, "
                          << "bar jedno slovo i bar jedan broj.\n";
                continue;
            }

            std::string potvrda = unos::unesiLozinku("Potvrdite lozinku: ");
            if (novaLozinka != potvrda)
            {
                std::cout << "Greška: lozinke se ne podudaraju. Pokušajte ponovo.\n";
                continue;
            }

            return lozinka::hesiraj(novaLozinka);
        }
    }

    std::string formatirajBrojKartice(int broj)
    {
        std::ostringstream tok;
        tok << "CL-" << std::setw(4) << std::setfill('0') << broj;
        return tok.str();
    }

    bool brojKarticePostoji(const std::vector<Clan>& clanovi, const std::string& brojKartice)
    {
        for (const Clan& clan : clanovi)
        {
            if (clan.getBrojKartice() == brojKartice)
            {
                return true;
            }
        }
        return false;
    }

    int izvuciBrojIzKartice(const std::string& brojKartice)
    {
        const std::string prefiks = "CL-";
        if (brojKartice.size() <= prefiks.size() ||
            brojKartice.compare(0, prefiks.size(), prefiks) != 0)
        {
            return 0;
        }

        std::string ostatak = brojKartice.substr(prefiks.size());
        if (ostatak.empty() || ostatak[0] == '-')
        {
            return 0;
        }

        try
        {
            std::size_t pozicija = 0;
            int vrijednost = std::stoi(ostatak, &pozicija);
            if (pozicija != ostatak.size() || vrijednost <= 0)
            {
                return 0;
            }
            return vrijednost;
        }
        catch (...)
        {
            return 0;
        }
    }

    int generisiSljedeciId(const std::vector<Clan>& clanovi)
    {
        int maxId = 0;
        for (const Clan& clan : clanovi)
        {
            if (clan.getId() > maxId)
            {
                maxId = clan.getId();
            }
        }
        return maxId + 1;
    }

    std::string generisiJedinstvenBrojKartice(const std::vector<Clan>& clanovi)
    {
        int maxBroj = 0;
        for (const Clan& clan : clanovi)
        {
            int broj = izvuciBrojIzKartice(clan.getBrojKartice());
            if (broj > maxBroj)
            {
                maxBroj = broj;
            }
        }

        int kandidat = maxBroj + 1;
        while (brojKarticePostoji(clanovi, formatirajBrojKartice(kandidat)))
        {
            ++kandidat;
        }
        return formatirajBrojKartice(kandidat);
    }

    std::string uMalaSlova(const std::string& tekst)
    {
        std::string rezultat = tekst;
        std::transform(rezultat.begin(), rezultat.end(), rezultat.begin(), [](unsigned char c)
        {
            return static_cast<char>(std::tolower(c));
        });
        return rezultat;
    }

    bool sadrziBezObziraNaVelicinu(const std::string& tekst, const std::string& pojam)
    {
        return uMalaSlova(tekst).find(uMalaSlova(pojam)) != std::string::npos;
    }

    std::vector<Clan> pretraziClanove(const std::vector<Clan>& clanovi,
                                      int kriterijum,
                                      const std::string& pojam)
    {
        std::vector<Clan> rezultati;
        for (const Clan& clan : clanovi)
        {
            bool poklapanje = false;
            if (kriterijum == 1)
            {
                std::string punoIme = clan.getIme() + " " + clan.getPrezime();
                poklapanje = sadrziBezObziraNaVelicinu(clan.getIme(), pojam) ||
                             sadrziBezObziraNaVelicinu(clan.getPrezime(), pojam) ||
                             sadrziBezObziraNaVelicinu(punoIme, pojam);
            }
            else if (kriterijum == 2)
            {
                poklapanje = sadrziBezObziraNaVelicinu(clan.getKorisnickoIme(), pojam);
            }
            else if (kriterijum == 3)
            {
                poklapanje = sadrziBezObziraNaVelicinu(clan.getBrojKartice(), pojam);
            }

            if (poklapanje)
            {
                rezultati.push_back(clan);
            }
        }
        return rezultati;
    }

    std::optional<std::string> izaberiClanaZaIzmjenu(const std::filesystem::path& putanjaClanovi)
    {
        while (true)
        {
            int kriterijum = unos::prikaziMeni(
                "Pretraga člana za izmjenu",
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
                std::cout << "Greška: nije pronađen nijedan član koji odgovara unesenom pojmu.\n";
                continue;
            }

            std::cout << "\n--- Pronađeni članovi ---\n";
            for (std::size_t i = 0; i < rezultati.size(); ++i)
            {
                const Clan& c = rezultati[i];
                std::cout << "  " << (i + 1) << ". " << c.getBrojKartice()
                          << " | " << c.getIme() << " " << c.getPrezime()
                          << " | Korisničko ime: " << c.getKorisnickoIme()
                          << " | Kontakt: " << c.getKontakt()
                          << " | Status: " << c.getStatusAktivnosti() << "\n";
            }

            int izborClana = unos::unesiCijeliBroj(
                "Izaberite redni broj člana (0 za povratak): ",
                0,
                static_cast<int>(rezultati.size()));
            if (izborClana == 0)
            {
                continue;
            }

            return rezultati[static_cast<std::size_t>(izborClana - 1)].getBrojKartice();
        }
    }

    std::optional<Clan> pronadjiPoBrojuKartice(const std::vector<Clan>& clanovi,
                                               const std::string& brojKartice)
    {
        for (const Clan& clan : clanovi)
        {
            if (clan.getBrojKartice() == brojKartice)
            {
                return clan;
            }
        }
        return std::nullopt;
    }

    void prikaziPodatkeClana(const Clan& clan)
    {
        std::cout << "\n--- Podaci člana ---\n"
                  << "ID: " << clan.getId() << "\n"
                  << "Broj kartice: " << clan.getBrojKartice() << "\n"
                  << "Ime: " << clan.getIme() << "\n"
                  << "Prezime: " << clan.getPrezime() << "\n"
                  << "Kontakt: " << clan.getKontakt() << "\n"
                  << "Korisničko ime: " << clan.getKorisnickoIme() << "\n"
                  << "Status: " << clan.getStatusAktivnosti() << "\n";
    }

    void ukloniNalogIzFajla(const std::filesystem::path& putanjaNalozi,
                            const std::string& korisnickoIme)
    {
        SkladisteFajlova::izmijeniRedove(putanjaNalozi, [&](std::vector<std::string>& redovi)
        {
            for (auto it = redovi.begin(); it != redovi.end(); ++it)
            {
                KorisnickiNalog nalog = KorisnickiNalog::izReda(*it);
                if (nalog.getKorisnickoIme() == korisnickoIme)
                {
                    redovi.erase(it);
                    break;
                }
            }
        });
    }

    void azurirajTekstualnoPoljeClana(const std::filesystem::path& putanjaClanovi,
                                      const std::string& brojKartice,
                                      int indeksPolja,
                                      const std::string& novaVrijednost)
    {
        SkladisteFajlova::izmijeniRedove(putanjaClanovi, [&](std::vector<std::string>& redovi)
        {
            for (std::string& red : redovi)
            {
                Clan clan = Clan::izReda(red);
                if (clan.getBrojKartice() == brojKartice)
                {
                    if (indeksPolja == 1)
                    {
                        clan.setIme(novaVrijednost);
                    }
                    else if (indeksPolja == 2)
                    {
                        clan.setPrezime(novaVrijednost);
                    }
                    else if (indeksPolja == 3)
                    {
                        clan.setKontakt(novaVrijednost);
                    }
                    red = clan.uRed();
                    break;
                }
            }
        });
    }
}

std::vector<Clan> UpravljanjeClanovima::ucitajClanove(
    const std::filesystem::path& putanjaClanovi)
{
    std::vector<std::string> redovi = SkladisteFajlova::procitajRedove(putanjaClanovi);
    std::vector<Clan> clanovi;
    clanovi.reserve(redovi.size());

    for (const std::string& red : redovi)
    {
        clanovi.push_back(Clan::izReda(red));
    }

    return clanovi;
}

void UpravljanjeClanovima::registrujNovogClana(
    const std::filesystem::path& putanjaClanovi,
    const std::filesystem::path& putanjaNalozi)
{
    std::cout << "\n=== Registracija novog člana ===\n";

    std::string ime = unos::unesiTekst("Ime (0 za povratak): ");
    if (ime == "0")
    {
        std::cout << "Registracija člana je otkazana.\n";
        return;
    }

    std::string prezime = unos::unesiTekst("Prezime: ");
    std::string kontakt = unos::unesiTekst("Kontakt podaci: ");

    std::string korisnickoIme;
    while (true)
    {
        korisnickoIme = unos::unesiTekst("Korisničko ime (0 za povratak): ");
        if (korisnickoIme == "0")
        {
            std::cout << "Registracija člana je otkazana.\n";
            return;
        }

        if (korisnickoImePostojiUSistemu(korisnickoIme, putanjaClanovi, putanjaNalozi))
        {
            std::cout << "Greška: korisničko ime '" << korisnickoIme
                      << "' već postoji. Unesite drugo korisničko ime.\n";
            continue;
        }
        break;
    }

    std::string hes = unesiValidnuLozinkuSaPotvrdom();

    int potvrda = unos::prikaziMeni(
        "Potvrda registracije člana '" + ime + " " + prezime + "'",
        {"Potvrdi registraciju"},
        "Odustani");
    if (potvrda == 0)
    {
        std::cout << "Registracija člana je otkazana.\n";
        return;
    }

    bool dodatUNaloge = false;
    SkladisteFajlova::izmijeniRedove(putanjaNalozi, [&](std::vector<std::string>& redovi)
    {
        for (const std::string& red : redovi)
        {
            KorisnickiNalog postojeci = KorisnickiNalog::izReda(red);
            if (postojeci.getKorisnickoIme() == korisnickoIme)
            {
                return;
            }
        }

        KorisnickiNalog noviNalog(korisnickoIme, hes, "clan", "aktivan", 0, 0);
        redovi.push_back(noviNalog.uRed());
        dodatUNaloge = true;
    });

    if (!dodatUNaloge)
    {
        std::cout << "Greška: korisničko ime '" << korisnickoIme
                  << "' je u međuvremenu zauzeto.\n";
        return;
    }

    bool dodatUClanove = false;
    std::string dodijeljeniBrojKartice;
    SkladisteFajlova::izmijeniRedove(putanjaClanovi, [&](std::vector<std::string>& redovi)
    {
        std::vector<Clan> postojeciClanovi;
        postojeciClanovi.reserve(redovi.size());

        for (const std::string& red : redovi)
        {
            Clan c = Clan::izReda(red);
            if (c.getKorisnickoIme() == korisnickoIme)
            {
                return;
            }
            postojeciClanovi.push_back(c);
        }

        int noviId = generisiSljedeciId(postojeciClanovi);
        dodijeljeniBrojKartice = generisiJedinstvenBrojKartice(postojeciClanovi);

        Clan noviClan(
            noviId,
            ime,
            prezime,
            kontakt,
            korisnickoIme,
            hes,
            dodijeljeniBrojKartice,
            "aktivan",
            0,
            0);

        redovi.push_back(noviClan.uRed());
        dodatUClanove = true;
    });

    if (!dodatUClanove)
    {
        ukloniNalogIzFajla(putanjaNalozi, korisnickoIme);
        std::cout << "Greška: korisničko ime '" << korisnickoIme
                  << "' već postoji u evidenciji članova.\n";
        return;
    }

    std::cout << "Član '" << ime << " " << prezime
              << "' je uspješno registrovan. Broj članske kartice: "
              << dodijeljeniBrojKartice << "\n";
}

void UpravljanjeClanovima::izmijeniPodatkeClana(
    const std::filesystem::path& putanjaClanovi,
    const std::filesystem::path& putanjaNalozi)
{
    std::cout << "\n=== Izmjena podataka i lozinke člana ===\n";

    std::optional<std::string> izabraniBrojKartice = izaberiClanaZaIzmjenu(putanjaClanovi);
    if (!izabraniBrojKartice.has_value())
    {
        return;
    }
    std::string brojKartice = izabraniBrojKartice.value();

    while (true)
    {
        std::vector<Clan> clanovi = ucitajClanove(putanjaClanovi);
        std::optional<Clan> trenutni = pronadjiPoBrojuKartice(clanovi, brojKartice);
        if (!trenutni.has_value())
        {
            std::cout << "Greška: izabrani član više ne postoji u evidenciji.\n";
            return;
        }

        prikaziPodatkeClana(trenutni.value());

        int izbor = unos::prikaziMeni(
            "Izmjena podataka člana (" + brojKartice + ")",
            {
                "Izmjena imena",
                "Izmjena prezimena",
                "Izmjena kontakt podataka",
                "Izmjena korisničkog imena",
                "Promjena lozinke"
            },
            "Povratak");

        if (izbor == 0)
        {
            break;
        }

        if (izbor == 1)
        {
            std::string novoIme = unos::unesiTekst("Novo ime: ");
            azurirajTekstualnoPoljeClana(putanjaClanovi, brojKartice, 1, novoIme);
            std::cout << "Ime člana je uspješno izmijenjeno.\n";
        }
        else if (izbor == 2)
        {
            std::string novoPrezime = unos::unesiTekst("Novo prezime: ");
            azurirajTekstualnoPoljeClana(putanjaClanovi, brojKartice, 2, novoPrezime);
            std::cout << "Prezime člana je uspješno izmijenjeno.\n";
        }
        else if (izbor == 3)
        {
            std::string noviKontakt = unos::unesiTekst("Novi kontakt podaci: ");
            azurirajTekstualnoPoljeClana(putanjaClanovi, brojKartice, 3, noviKontakt);
            std::cout << "Kontakt podaci su uspješno izmijenjeni.\n";
        }
        else if (izbor == 4)
        {
            std::string novoKorisnickoIme =
                unos::unesiTekst("Novo korisničko ime (0 za odustajanje): ");
            if (novoKorisnickoIme == "0")
            {
                continue;
            }

            std::string staroKorisnickoIme = trenutni->getKorisnickoIme();
            if (novoKorisnickoIme == staroKorisnickoIme)
            {
                std::cout << "Korisničko ime je ostalo nepromijenjeno.\n";
                continue;
            }

            if (korisnickoImePostojiUSistemu(novoKorisnickoIme, putanjaClanovi, putanjaNalozi))
            {
                std::cout << "Greška: korisničko ime '" << novoKorisnickoIme
                          << "' već postoji.\n";
                continue;
            }

            bool zauzetoUNalozima = false;
            bool pronadjenUNalozima = false;
            SkladisteFajlova::izmijeniRedove(putanjaNalozi, [&](std::vector<std::string>& redovi)
            {
                for (const std::string& red : redovi)
                {
                    KorisnickiNalog n = KorisnickiNalog::izReda(red);
                    if (n.getKorisnickoIme() == novoKorisnickoIme)
                    {
                        zauzetoUNalozima = true;
                        return;
                    }
                }

                for (std::string& red : redovi)
                {
                    KorisnickiNalog n = KorisnickiNalog::izReda(red);
                    if (n.getKorisnickoIme() == staroKorisnickoIme)
                    {
                        n.setKorisnickoIme(novoKorisnickoIme);
                        red = n.uRed();
                        pronadjenUNalozima = true;
                        break;
                    }
                }

                if (!pronadjenUNalozima)
                {
                    KorisnickiNalog noviNalog(
                        novoKorisnickoIme,
                        trenutni->getHesLozinke(),
                        "clan",
                        trenutni->getStatusAktivnosti(),
                        trenutni->getBrNeuspjesnihPokusaja(),
                        trenutni->getVrijemeZakljucavanja());
                    redovi.push_back(noviNalog.uRed());
                }
            });

            if (zauzetoUNalozima)
            {
                std::cout << "Greška: korisničko ime '" << novoKorisnickoIme
                          << "' je u međuvremenu zauzeto.\n";
                continue;
            }

            bool zauzetoUClanu = false;
            bool izmijenjenClan = false;
            SkladisteFajlova::izmijeniRedove(putanjaClanovi, [&](std::vector<std::string>& redovi)
            {
                for (const std::string& red : redovi)
                {
                    Clan c = Clan::izReda(red);
                    if (c.getKorisnickoIme() == novoKorisnickoIme)
                    {
                        zauzetoUClanu = true;
                        return;
                    }
                }

                for (std::string& red : redovi)
                {
                    Clan c = Clan::izReda(red);
                    if (c.getBrojKartice() == brojKartice)
                    {
                        c.setKorisnickoIme(novoKorisnickoIme);
                        red = c.uRed();
                        izmijenjenClan = true;
                        break;
                    }
                }
            });

            if (zauzetoUClanu || !izmijenjenClan)
            {
                SkladisteFajlova::izmijeniRedove(putanjaNalozi, [&](std::vector<std::string>& redovi)
                {
                    for (std::string& red : redovi)
                    {
                        KorisnickiNalog n = KorisnickiNalog::izReda(red);
                        if (n.getKorisnickoIme() == novoKorisnickoIme)
                        {
                            n.setKorisnickoIme(staroKorisnickoIme);
                            red = n.uRed();
                            break;
                        }
                    }
                });

                std::cout << "Greška: nije moguće izmijeniti korisničko ime.\n";
                continue;
            }

            std::cout << "Korisničko ime je uspješno izmijenjeno.\n";
        }
        else if (izbor == 5)
        {
            std::string noviHes = unesiValidnuLozinkuSaPotvrdom();
            std::string korisnickoIme = trenutni->getKorisnickoIme();

            SkladisteFajlova::izmijeniRedove(putanjaClanovi, [&](std::vector<std::string>& redovi)
            {
                for (std::string& red : redovi)
                {
                    Clan c = Clan::izReda(red);
                    if (c.getBrojKartice() == brojKartice)
                    {
                        c.setHesLozinke(noviHes);
                        red = c.uRed();
                        break;
                    }
                }
            });

            SkladisteFajlova::izmijeniRedove(putanjaNalozi, [&](std::vector<std::string>& redovi)
            {
                bool pronadjen = false;
                for (std::string& red : redovi)
                {
                    KorisnickiNalog n = KorisnickiNalog::izReda(red);
                    if (n.getKorisnickoIme() == korisnickoIme)
                    {
                        n.setHesLozinke(noviHes);
                        red = n.uRed();
                        pronadjen = true;
                        break;
                    }
                }

                if (!pronadjen)
                {
                    KorisnickiNalog noviNalog(
                        korisnickoIme,
                        noviHes,
                        "clan",
                        trenutni->getStatusAktivnosti(),
                        trenutni->getBrNeuspjesnihPokusaja(),
                        trenutni->getVrijemeZakljucavanja());
                    redovi.push_back(noviNalog.uRed());
                }
            });

            std::cout << "Lozinka člana je uspješno izmijenjena.\n";
        }
    }
}
