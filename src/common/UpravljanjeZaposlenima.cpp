#include "UpravljanjeZaposlenima.h"
#include "Dogadjaji.h"
#include "Lozinka.h"
#include "SkladisteFajlova.h"
#include "Unos.h"
#include "UpravljanjeNalozima.h"
#include "UpravljanjePersonalnim.h"
#include "UpravljanjeZamjenama.h"
#include "FormatPodatka.h"
#include "Obavjestenje.h"
#include <cstddef>
#include <iostream>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace
{
    std::string nazivUlogeZaPrikaz(const std::string& uloga)
    {
        if (uloga == "recepcija")
        {
            return "Recepcioner";
        }
        if (uloga == "trener")
        {
            return "Trener";
        }
        if (uloga == "uprava")
        {
            return "Uprava";
        }
        return uloga;
    }

    std::string statusZaPrikaz(const std::string& statusAktivnosti)
    {
        if (statusAktivnosti == "aktivan")
        {
            return "aktivan";
        }
        return "deaktiviran";
    }

    std::optional<Zaposleni> pronadjiZaposlenog(const std::vector<Zaposleni>& zaposleni,
                                                const std::string& korisnickoIme)
    {
        for (const Zaposleni& z : zaposleni)
        {
            if (z.getKorisnickoIme() == korisnickoIme)
            {
                return z;
            }
        }
        return std::nullopt;
    }

    std::vector<KorisnickiNalog> ucitajNalogeZaposlenih(const std::filesystem::path& putanjaNalozi)
    {
        std::vector<KorisnickiNalog> sviNalozi = UpravljanjeNalozima::ucitajNaloge(putanjaNalozi);
        std::vector<KorisnickiNalog> uprava;
        std::vector<KorisnickiNalog> recepcija;
        std::vector<KorisnickiNalog> treneri;

        for (const KorisnickiNalog& nalog : sviNalozi)
        {
            if (nalog.getUloga() == "uprava")
            {
                uprava.push_back(nalog);
            }
            else if (nalog.getUloga() == "recepcija")
            {
                recepcija.push_back(nalog);
            }
            else if (nalog.getUloga() == "trener")
            {
                treneri.push_back(nalog);
            }
        }

        std::vector<KorisnickiNalog> naloziZaposlenih;
        naloziZaposlenih.reserve(uprava.size() + recepcija.size() + treneri.size());
        naloziZaposlenih.insert(naloziZaposlenih.end(), uprava.begin(), uprava.end());
        naloziZaposlenih.insert(naloziZaposlenih.end(), recepcija.begin(), recepcija.end());
        naloziZaposlenih.insert(naloziZaposlenih.end(), treneri.begin(), treneri.end());
        return naloziZaposlenih;
    }

    bool korisnickoImePostoji(const std::vector<KorisnickiNalog>& sviNalozi,
                              const std::string& korisnickoIme)
    {
        for (const KorisnickiNalog& nalog : sviNalozi)
        {
            if (nalog.getKorisnickoIme() == korisnickoIme)
            {
                return true;
            }
        }
        return false;
    }

    std::size_t prebrojAktivneNalogeUprave(const std::vector<KorisnickiNalog>& sviNalozi)
    {
        std::size_t broj = 0;
        for (const KorisnickiNalog& nalog : sviNalozi)
        {
            if (nalog.getUloga() == "uprava" && nalog.getStatusAktivnosti() == "aktivan")
            {
                ++broj;
            }
        }
        return broj;
    }

    void ispisiJedanNalogZaposlenog(std::size_t redniBroj,
                                   const KorisnickiNalog& nalog,
                                   const std::vector<Zaposleni>& podaciZaposlenih)
    {
        std::optional<Zaposleni> podaci =
            pronadjiZaposlenog(podaciZaposlenih, nalog.getKorisnickoIme());

        std::string imeIPrezime = "-";
        if (nalog.getKorisnickoIme() != "admin" && podaci.has_value())
        {
            std::string spojeno = podaci->getIme() + " " + podaci->getPrezime();
            if (!podaci->getIme().empty() || !podaci->getPrezime().empty())
            {
                imeIPrezime = spojeno;
            }
        }

        std::cout << "  " << redniBroj << ". " << nalog.getKorisnickoIme()
                  << " | Ime i prezime: " << imeIPrezime;

        if (nalog.getUloga() == "trener")
        {
            std::string spec = (podaci.has_value() && !podaci->getSpecijalizacija().empty())
                ? podaci->getSpecijalizacija()
                : "-";
            std::cout << " | Specijalizacija: " << spec;
        }

        std::cout << " | Status: " << statusZaPrikaz(nalog.getStatusAktivnosti()) << "\n";
    }

    void ispisiListuZaposlenih(const std::vector<KorisnickiNalog>& naloziZaposlenih,
                               const std::vector<Zaposleni>& podaciZaposlenih)
    {
        std::cout << "\n--- Lista naloga zaposlenih ---\n";
        if (naloziZaposlenih.empty())
        {
            std::cout << "Nema evidentiranih naloga zaposlenih.\n";
            return;
        }

        const std::vector<std::pair<std::string, std::string>> grupe = {
            {"uprava", "Uprava"},
            {"recepcija", "Recepcioneri"},
            {"trener", "Treneri"}
        };

        for (const auto& grupa : grupe)
        {
            std::cout << "\n[" << grupa.second << "]\n";
            bool imaNalogaUGrupi = false;

            for (std::size_t i = 0; i < naloziZaposlenih.size(); ++i)
            {
                if (naloziZaposlenih[i].getUloga() == grupa.first)
                {
                    ispisiJedanNalogZaposlenog(i + 1, naloziZaposlenih[i], podaciZaposlenih);
                    imaNalogaUGrupi = true;
                }
            }

            if (!imaNalogaUGrupi)
            {
                std::cout << "  (nema naloga)\n";
            }
        }
    }

    std::optional<std::string> izaberiUlogu()
    {
        int izbor = unos::prikaziMeni(
            "Izbor uloge",
            {"Recepcioner", "Trener", "Uprava"},
            "Odustani");

        if (izbor == 1)
        {
            return "recepcija";
        }
        if (izbor == 2)
        {
            return "trener";
        }
        if (izbor == 3)
        {
            return "uprava";
        }
        return std::nullopt;
    }

    std::string unesiValidnuLozinkuSaPotvrdom()
    {
        while (true)
        {
            std::string novaLozinka = unos::unesiLozinku("Unesite lozinku: ");
            if (!lozinka::jeIspravna(novaLozinka))
            {
                std::cout << "Greška: lozinka mora imati najmanje 8 znakova, bar jedno slovo i bar jedan broj.\n";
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

    void kreirajNalogZaposlenog(const std::filesystem::path& putanjaNalozi,
                                const std::filesystem::path& putanjaZaposleni)
    {
        std::cout << "\n=== Kreiranje novog naloga zaposlenog ===\n";

        std::string korisnickoIme;
        while (true)
        {
            korisnickoIme = unos::unesiTekst("Korisničko ime (0 za povratak): ");
            if (korisnickoIme == "0")
            {
                std::cout << "Kreiranje naloga je otkazano.\n";
                return;
            }

            std::vector<KorisnickiNalog> sviNalozi =
                UpravljanjeNalozima::ucitajNaloge(putanjaNalozi);
            if (korisnickoImePostoji(sviNalozi, korisnickoIme))
            {
                std::cout << "Greška: korisničko ime '" << korisnickoIme
                          << "' već postoji. Pokušajte ponovo.\n";
                continue;
            }
            break;
        }

        std::string hes = unesiValidnuLozinkuSaPotvrdom();

        std::string ime = unos::unesiTekst("Ime: ");
        std::string prezime = unos::unesiTekst("Prezime: ");

        std::optional<std::string> ulogaOpt = izaberiUlogu();
        if (!ulogaOpt.has_value())
        {
            std::cout << "Kreiranje naloga je otkazano.\n";
            return;
        }
        std::string uloga = ulogaOpt.value();

        std::string specijalizacija;
        if (uloga == "trener")
        {
            specijalizacija = unos::unesiTekst("Specijalizacija trenera: ");
        }

        bool uspjesnoDodatNalog = false;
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

            KorisnickiNalog noviNalog(korisnickoIme, hes, uloga, "aktivan", 0, 0);
            redovi.push_back(noviNalog.uRed());
            uspjesnoDodatNalog = true;
        });

        if (!uspjesnoDodatNalog)
        {
            std::cout << "Greška: korisničko ime '" << korisnickoIme
                      << "' je u međuvremenu zauzeto.\n";
            return;
        }

        SkladisteFajlova::izmijeniRedove(putanjaZaposleni, [&](std::vector<std::string>& redovi)
        {
            Zaposleni noviZaposleni(korisnickoIme, ime, prezime, specijalizacija);
            redovi.push_back(noviZaposleni.uRed());
        });

        std::cout << "Nalog zaposlenog '" << korisnickoIme << "' je uspješno kreiran.\n";
    }

    void azurirajZaposlenogUFajlu(const std::filesystem::path& putanjaZaposleni,
                                  const std::string& staroKorisnickoIme,
                                  const std::string& novoKorisnickoIme,
                                  const std::optional<std::string>& novoIme,
                                  const std::optional<std::string>& novoPrezime,
                                  const std::optional<std::string>& novaSpecijalizacija)
    {
        SkladisteFajlova::izmijeniRedove(putanjaZaposleni, [&](std::vector<std::string>& redovi)
        {
            bool pronadjen = false;
            for (std::string& red : redovi)
            {
                Zaposleni z = Zaposleni::izReda(red);
                if (z.getKorisnickoIme() == staroKorisnickoIme)
                {
                    z.setKorisnickoIme(novoKorisnickoIme);
                    if (novoIme.has_value())
                    {
                        z.setIme(novoIme.value());
                    }
                    if (novoPrezime.has_value())
                    {
                        z.setPrezime(novoPrezime.value());
                    }
                    if (novaSpecijalizacija.has_value())
                    {
                        z.setSpecijalizacija(novaSpecijalizacija.value());
                    }
                    red = z.uRed();
                    pronadjen = true;
                    break;
                }
            }

            if (!pronadjen && novoKorisnickoIme != "admin")
            {
                Zaposleni novi(
                    novoKorisnickoIme,
                    novoIme.value_or(""),
                    novoPrezime.value_or(""),
                    novaSpecijalizacija.value_or(""));
                redovi.push_back(novi.uRed());
            }
        });
    }

    // u jednoj koloni fajla zamjenjuje staro korisničko ime novim
    void zamijeniImeUFajlu(const std::filesystem::path& putanja,
                           std::size_t kolona,
                           const std::string& staroIme,
                           const std::string& novoIme)
    {
        SkladisteFajlova::izmijeniRedove(putanja, [&](std::vector<std::string>& redovi)
        {
            for (std::string& red : redovi)
            {
                std::vector<std::string> polja = FormatPodatka::razdvojiRed(red);
                if (kolona < polja.size() && polja[kolona] == staroIme)
                {
                    polja[kolona] = novoIme;
                    red = FormatPodatka::spojiRed(polja);
                }
            }
        });
    }

    // treninzi, paketi i ostali podaci trenera ostaju vezani za njega i poslije promjene imena
    void prebaciPodatkeNaNovoIme(const std::string& staroIme, const std::string& novoIme)
    {
        zamijeniImeUFajlu("data/grupni_treninzi.txt", 2, staroIme, novoIme);
        zamijeniImeUFajlu("data/clanarine.txt", 14, staroIme, novoIme);
        zamijeniImeUFajlu("data/termini_dostupnosti.txt", 1, staroIme, novoIme);
        zamijeniImeUFajlu("data/zahtjevi_personalnih.txt", 2, staroIme, novoIme);
        zamijeniImeUFajlu("data/zahtjevi_zamjene.txt", 2, staroIme, novoIme);
        zamijeniImeUFajlu("data/zahtjevi_zamjene.txt", 3, staroIme, novoIme);
        zamijeniImeUFajlu("data/napredak.txt", 2, staroIme, novoIme);

        // u obavještenjima ista kolona sadrži i ID člana, pa se provjerava i uloga
        SkladisteFajlova::izmijeniRedove("data/obavjestenja.txt", [&](std::vector<std::string>& redovi)
        {
            for (std::string& red : redovi)
            {
                Obavjestenje obavjestenje = Obavjestenje::izReda(red);
                if (obavjestenje.getUloga() == "trener" && obavjestenje.getKorisnikId() == staroIme)
                {
                    obavjestenje.setKorisnikId(novoIme);
                    red = obavjestenje.uRed();
                }
            }
        });
    }

    void izmijeniNalogZaposlenog(KorisnickiNalog& prijavljeniNalog,
                                 const std::filesystem::path& putanjaNalozi,
                                 const std::filesystem::path& putanjaZaposleni)
    {
        std::vector<KorisnickiNalog> naloziZaposlenih = ucitajNalogeZaposlenih(putanjaNalozi);
        std::vector<Zaposleni> podaciZaposlenih =
            UpravljanjeZaposlenima::ucitajZaposlene(putanjaZaposleni);

        ispisiListuZaposlenih(naloziZaposlenih, podaciZaposlenih);
        if (naloziZaposlenih.empty())
        {
            return;
        }

        int izborNaloga = unos::unesiCijeliBroj(
            "Izaberite redni broj naloga za izmjenu (0 za povratak): ",
            0,
            static_cast<int>(naloziZaposlenih.size()));
        if (izborNaloga == 0)
        {
            return;
        }

        std::string izabranoKorisnickoIme =
            naloziZaposlenih[static_cast<std::size_t>(izborNaloga - 1)].getKorisnickoIme();

        while (true)
        {
            std::vector<KorisnickiNalog> sviNalozi =
                UpravljanjeNalozima::ucitajNaloge(putanjaNalozi);
            std::optional<KorisnickiNalog> trenutniNalog;
            for (const KorisnickiNalog& n : sviNalozi)
            {
                if (n.getKorisnickoIme() == izabranoKorisnickoIme)
                {
                    trenutniNalog = n;
                    break;
                }
            }

            if (!trenutniNalog.has_value())
            {
                std::cout << "Greška: izabrani nalog više ne postoji.\n";
                return;
            }

            if (izabranoKorisnickoIme == "admin")
            {
                if (prijavljeniNalog.getKorisnickoIme() != "admin")
                {
                    std::cout << "Greška: samo nalog 'admin' može mijenjati sopstvenu lozinku.\n";
                    return;
                }

                std::cout << "\nNapomena: za nalog 'admin' nije dozvoljena promjena korisničkog imena ni uloge.\n";
                int izbor = unos::prikaziMeni(
                    "Izmjena naloga (admin)",
                    {"Promjena lozinke"},
                    "Povratak");

                if (izbor == 0)
                {
                    break;
                }

                std::string noviHes = unesiValidnuLozinkuSaPotvrdom();
                SkladisteFajlova::izmijeniRedove(putanjaNalozi, [&](std::vector<std::string>& redovi)
                {
                    for (std::string& red : redovi)
                    {
                        KorisnickiNalog n = KorisnickiNalog::izReda(red);
                        if (n.getKorisnickoIme() == "admin")
                        {
                            n.setHesLozinke(noviHes);
                            red = n.uRed();
                            break;
                        }
                    }
                });

                if (prijavljeniNalog.getKorisnickoIme() == "admin")
                {
                    prijavljeniNalog.setHesLozinke(noviHes);
                }

                std::cout << "Lozinka za nalog 'admin' je uspješno izmijenjena.\n";
                continue;
            }

            if (prijavljeniNalog.getKorisnickoIme() != "admin" &&
                trenutniNalog->getUloga() == "uprava" &&
                izabranoKorisnickoIme != prijavljeniNalog.getKorisnickoIme())
            {
                std::cout << "Greška: samo nalog 'admin' može mijenjati druge naloge Uprave.\n";
                return;
            }

            std::vector<std::string> opcijeIzmjene = {
                "Izmjena imena",
                "Izmjena prezimena",
                "Izmjena korisničkog imena",
                "Izmjena uloge",
                "Promjena lozinke"
            };
            if (trenutniNalog->getUloga() == "trener")
            {
                opcijeIzmjene.push_back("Izmjena specijalizacije");
            }

            int izbor = unos::prikaziMeni(
                "Izmjena naloga (" + izabranoKorisnickoIme + ")",
                opcijeIzmjene,
                "Povratak");

            if (izbor == 0)
            {
                break;
            }

            if (izbor == 1)
            {
                std::string novoIme = unos::unesiTekst("Novo ime: ");
                azurirajZaposlenogUFajlu(
                    putanjaZaposleni,
                    izabranoKorisnickoIme,
                    izabranoKorisnickoIme,
                    novoIme,
                    std::nullopt,
                    std::nullopt);
                std::cout << "Ime je uspješno izmijenjeno.\n";
            }
            else if (izbor == 2)
            {
                std::string novoPrezime = unos::unesiTekst("Novo prezime: ");
                azurirajZaposlenogUFajlu(
                    putanjaZaposleni,
                    izabranoKorisnickoIme,
                    izabranoKorisnickoIme,
                    std::nullopt,
                    novoPrezime,
                    std::nullopt);
                std::cout << "Prezime je uspješno izmijenjeno.\n";
            }
            else if (izbor == 3)
            {
                std::string novoKorisnickoIme = unos::unesiTekst("Novo korisničko ime (0 za odustajanje): ");
                if (novoKorisnickoIme == "0")
                {
                    continue;
                }
                if (novoKorisnickoIme == izabranoKorisnickoIme)
                {
                    std::cout << "Korisničko ime je ostalo nepromijenjeno.\n";
                    continue;
                }

                bool zauzeto = false;
                bool uspjesno = false;
                SkladisteFajlova::izmijeniRedove(putanjaNalozi, [&](std::vector<std::string>& redovi)
                {
                    for (const std::string& red : redovi)
                    {
                        KorisnickiNalog n = KorisnickiNalog::izReda(red);
                        if (n.getKorisnickoIme() == novoKorisnickoIme)
                        {
                            zauzeto = true;
                            return;
                        }
                    }

                    for (std::string& red : redovi)
                    {
                        KorisnickiNalog n = KorisnickiNalog::izReda(red);
                        if (n.getKorisnickoIme() == izabranoKorisnickoIme)
                        {
                            n.setKorisnickoIme(novoKorisnickoIme);
                            red = n.uRed();
                            uspjesno = true;
                            break;
                        }
                    }
                });

                if (zauzeto)
                {
                    std::cout << "Greška: korisničko ime '" << novoKorisnickoIme << "' već postoji.\n";
                    continue;
                }

                if (uspjesno)
                {
                    azurirajZaposlenogUFajlu(
                        putanjaZaposleni,
                        izabranoKorisnickoIme,
                        novoKorisnickoIme,
                        std::nullopt,
                        std::nullopt,
                        std::nullopt);
                    prebaciPodatkeNaNovoIme(izabranoKorisnickoIme, novoKorisnickoIme);

                    if (prijavljeniNalog.getKorisnickoIme() == izabranoKorisnickoIme)
                    {
                        prijavljeniNalog.setKorisnickoIme(novoKorisnickoIme);
                    }
                    izabranoKorisnickoIme = novoKorisnickoIme;
                    std::cout << "Korisničko ime je uspješno izmijenjeno.\n";
                }
            }
            else if (izbor == 4)
            {
                std::optional<std::string> novaUlogaOpt = izaberiUlogu();
                if (!novaUlogaOpt.has_value())
                {
                    continue;
                }

                std::string staraUloga = trenutniNalog->getUloga();
                std::string novaUloga = novaUlogaOpt.value();
                if (novaUloga == staraUloga)
                {
                    std::cout << "Nalog već ima izabranu ulogu.\n";
                    continue;
                }

                if (staraUloga == "uprava" &&
                    trenutniNalog->getStatusAktivnosti() == "aktivan" &&
                    prebrojAktivneNalogeUprave(sviNalozi) <= 1)
                {
                    std::cout << "Greška: nije moguće promijeniti ulogu jedinog preostalog aktivnog naloga Uprave.\n";
                    continue;
                }

                std::optional<std::string> novaSpecijalizacija = std::nullopt;
                if (novaUloga == "trener")
                {
                    novaSpecijalizacija = unos::unesiTekst("Unesite specijalizaciju trenera: ");
                }
                else if (staraUloga == "trener")
                {
                    novaSpecijalizacija = "";
                }

                bool blokiranoZbogPosljednjeUprave = false;
                bool uspjesno = false;
                SkladisteFajlova::izmijeniRedove(putanjaNalozi, [&](std::vector<std::string>& redovi)
                {
                    std::vector<KorisnickiNalog> trenutniNalozi;
                    trenutniNalozi.reserve(redovi.size());
                    for (const std::string& red : redovi)
                    {
                        trenutniNalozi.push_back(KorisnickiNalog::izReda(red));
                    }

                    if (staraUloga == "uprava" &&
                        trenutniNalog->getStatusAktivnosti() == "aktivan" &&
                        prebrojAktivneNalogeUprave(trenutniNalozi) <= 1)
                    {
                        blokiranoZbogPosljednjeUprave = true;
                        return;
                    }

                    for (std::string& red : redovi)
                    {
                        KorisnickiNalog n = KorisnickiNalog::izReda(red);
                        if (n.getKorisnickoIme() == izabranoKorisnickoIme)
                        {
                            n.setUloga(novaUloga);
                            red = n.uRed();
                            uspjesno = true;
                            break;
                        }
                    }
                });

                if (blokiranoZbogPosljednjeUprave)
                {
                    std::cout << "Greška: nije moguće promijeniti ulogu jedinog preostalog aktivnog naloga Uprave.\n";
                    continue;
                }

                if (uspjesno)
                {
                    if (novaSpecijalizacija.has_value())
                    {
                        azurirajZaposlenogUFajlu(
                            putanjaZaposleni,
                            izabranoKorisnickoIme,
                            izabranoKorisnickoIme,
                            std::nullopt,
                            std::nullopt,
                            novaSpecijalizacija);
                    }
                    // zaposleni više nije trener, pa se njegovi treninzi obrađuju kao kod deaktivacije
                    if (staraUloga == "trener")
                    {
                        UpravljanjeZaposlenima::obradiDeaktivacijuTrenera(izabranoKorisnickoIme);
                    }
                    if (prijavljeniNalog.getKorisnickoIme() == izabranoKorisnickoIme)
                    {
                        prijavljeniNalog.setUloga(novaUloga);
                    }

                    std::cout << "Uloga je uspješno izmijenjena u '" << nazivUlogeZaPrikaz(novaUloga) << "'.\n";
                    if (prijavljeniNalog.getUloga() != "uprava")
                    {
                        std::cout << "Vaša uloga više nije Uprava. Povratak na prijavu.\n";
                        return;
                    }
                }
            }
            else if (izbor == 5)
            {
                std::string noviHes = unesiValidnuLozinkuSaPotvrdom();
                SkladisteFajlova::izmijeniRedove(putanjaNalozi, [&](std::vector<std::string>& redovi)
                {
                    for (std::string& red : redovi)
                    {
                        KorisnickiNalog n = KorisnickiNalog::izReda(red);
                        if (n.getKorisnickoIme() == izabranoKorisnickoIme)
                        {
                            n.setHesLozinke(noviHes);
                            red = n.uRed();
                            break;
                        }
                    }
                });

                if (prijavljeniNalog.getKorisnickoIme() == izabranoKorisnickoIme)
                {
                    prijavljeniNalog.setHesLozinke(noviHes);
                }

                std::cout << "Lozinka je uspješno izmijenjena.\n";
            }
            else if (izbor == 6 && trenutniNalog->getUloga() == "trener")
            {
                std::string novaSpecijalizacija = unos::unesiTekst("Nova specijalizacija trenera: ");
                azurirajZaposlenogUFajlu(
                    putanjaZaposleni,
                    izabranoKorisnickoIme,
                    izabranoKorisnickoIme,
                    std::nullopt,
                    std::nullopt,
                    novaSpecijalizacija);
                std::cout << "Specijalizacija je uspješno izmijenjena.\n";
            }
        }
    }

    void promijeniStatusNalogaZaposlenog(const KorisnickiNalog& prijavljeniNalog,
                                         const std::filesystem::path& putanjaNalozi,
                                         const std::filesystem::path& putanjaZaposleni)
    {
        std::vector<KorisnickiNalog> naloziZaposlenih = ucitajNalogeZaposlenih(putanjaNalozi);
        std::vector<Zaposleni> podaciZaposlenih =
            UpravljanjeZaposlenima::ucitajZaposlene(putanjaZaposleni);

        ispisiListuZaposlenih(naloziZaposlenih, podaciZaposlenih);
        if (naloziZaposlenih.empty())
        {
            return;
        }

        int izborNaloga = unos::unesiCijeliBroj(
            "Izaberite redni broj naloga za aktivaciju/deaktivaciju (0 za povratak): ",
            0,
            static_cast<int>(naloziZaposlenih.size()));
        if (izborNaloga == 0)
        {
            return;
        }

        const KorisnickiNalog& izabrani =
            naloziZaposlenih[static_cast<std::size_t>(izborNaloga - 1)];

        if (izabrani.getStatusAktivnosti() == "aktivan")
        {
            if (izabrani.getKorisnickoIme() == "admin")
            {
                std::cout << "Greška: nalog 'admin' ne može biti deaktiviran.\n";
                return;
            }

            if (izabrani.getKorisnickoIme() == prijavljeniNalog.getKorisnickoIme())
            {
                std::cout << "Greška: ne možete deaktivirati sopstveni nalog. "
                          << "Za deaktivaciju naloga Uprave koristite nalog 'admin'.\n";
                return;
            }

            bool prijavljenAdmin = (prijavljeniNalog.getKorisnickoIme() == "admin");
            if (!prijavljenAdmin && izabrani.getUloga() == "uprava")
            {
                std::cout << "Greška: samo nalog 'admin' može deaktivirati druge naloge Uprave.\n";
                return;
            }

            std::vector<KorisnickiNalog> sviNalozi =
                UpravljanjeNalozima::ucitajNaloge(putanjaNalozi);
            if (!prijavljenAdmin &&
                izabrani.getUloga() == "uprava" &&
                prebrojAktivneNalogeUprave(sviNalozi) <= 1)
            {
                std::cout << "Greška: nije moguće deaktivirati jedini preostali aktivni nalog Uprave.\n";
                return;
            }

            int potvrda = unos::prikaziMeni(
                "Potvrda deaktivacije naloga '" + izabrani.getKorisnickoIme() + "'",
                {"Da, deaktiviraj nalog"},
                "Odustani");
            if (potvrda == 0)
            {
                std::cout << "Deaktivacija je otkazana.\n";
                return;
            }

            bool blokiranoZbogPosljednjeUprave = false;
            bool deaktiviran = false;
            bool bioTrener = false;

            SkladisteFajlova::izmijeniRedove(putanjaNalozi, [&](std::vector<std::string>& redovi)
            {
                std::vector<KorisnickiNalog> trenutniNalozi;
                trenutniNalozi.reserve(redovi.size());
                for (const std::string& red : redovi)
                {
                    trenutniNalozi.push_back(KorisnickiNalog::izReda(red));
                }

                for (std::size_t i = 0; i < trenutniNalozi.size(); ++i)
                {
                    if (trenutniNalozi[i].getKorisnickoIme() == izabrani.getKorisnickoIme())
                    {
                        if (!prijavljenAdmin &&
                            trenutniNalozi[i].getUloga() == "uprava" &&
                            trenutniNalozi[i].getStatusAktivnosti() == "aktivan" &&
                            prebrojAktivneNalogeUprave(trenutniNalozi) <= 1)
                        {
                            blokiranoZbogPosljednjeUprave = true;
                            return;
                        }

                        bioTrener = (trenutniNalozi[i].getUloga() == "trener");
                        trenutniNalozi[i].setStatusAktivnosti("neaktivan");
                        redovi[i] = trenutniNalozi[i].uRed();
                        deaktiviran = true;
                        break;
                    }
                }
            });

            if (blokiranoZbogPosljednjeUprave)
            {
                std::cout << "Greška: nije moguće deaktivirati jedini preostali aktivni nalog Uprave.\n";
                return;
            }

            if (deaktiviran)
            {
                if (bioTrener)
                {
                    UpravljanjeZaposlenima::obradiDeaktivacijuTrenera(izabrani.getKorisnickoIme());
                }
                std::cout << "Nalog '" << izabrani.getKorisnickoIme() << "' je uspješno deaktiviran.\n";
            }
        }
        else
        {
            if (prijavljeniNalog.getKorisnickoIme() != "admin" &&
                izabrani.getUloga() == "uprava")
            {
                std::cout << "Greška: samo nalog 'admin' može aktivirati druge naloge Uprave.\n";
                return;
            }

            int potvrda = unos::prikaziMeni(
                "Potvrda aktivacije naloga '" + izabrani.getKorisnickoIme() + "'",
                {"Da, aktiviraj nalog"},
                "Odustani");
            if (potvrda == 0)
            {
                std::cout << "Aktivacija je otkazana.\n";
                return;
            }

            bool aktiviran = false;
            SkladisteFajlova::izmijeniRedove(putanjaNalozi, [&](std::vector<std::string>& redovi)
            {
                for (std::string& red : redovi)
                {
                    KorisnickiNalog n = KorisnickiNalog::izReda(red);
                    if (n.getKorisnickoIme() == izabrani.getKorisnickoIme())
                    {
                        n.setStatusAktivnosti("aktivan");
                        red = n.uRed();
                        aktiviran = true;
                        break;
                    }
                }
            });

            if (aktiviran)
            {
                std::cout << "Nalog '" << izabrani.getKorisnickoIme() << "' je uspješno aktiviran.\n";
            }
        }
    }
}

std::vector<Zaposleni> UpravljanjeZaposlenima::ucitajZaposlene(
    const std::filesystem::path& putanjaZaposleni)
{
    std::vector<std::string> redovi = SkladisteFajlova::procitajRedove(putanjaZaposleni);
    std::vector<Zaposleni> zaposleni;
    zaposleni.reserve(redovi.size());

    for (const std::string& red : redovi)
    {
        zaposleni.push_back(Zaposleni::izReda(red));
    }

    return zaposleni;
}

void UpravljanjeZaposlenima::prikaziListuZaposlenih(
    const std::filesystem::path& putanjaNalozi,
    const std::filesystem::path& putanjaZaposleni)
{
    std::vector<KorisnickiNalog> naloziZaposlenih = ucitajNalogeZaposlenih(putanjaNalozi);
    std::vector<Zaposleni> podaciZaposlenih = ucitajZaposlene(putanjaZaposleni);
    ispisiListuZaposlenih(naloziZaposlenih, podaciZaposlenih);
}

void UpravljanjeZaposlenima::obradiDeaktivacijuTrenera(const std::string& korisnickoImeTrenera)
{
    int brojOtvorenihZahtjeva =
        UpravljanjeZamjenama::otvoriZahtjeveZaDeaktiviranogTrenera(korisnickoImeTrenera);
    if (brojOtvorenihZahtjeva > 0)
    {
        std::cout << "Automatski otvoreno zahtjeva za zamjenu za buduće grupne treninge: "
                  << brojOtvorenihZahtjeva << ".\n";
    }

    int brojOtkazanihPersonalnih =
        UpravljanjePersonalnim::otkaziBuduceTreningeDeaktiviranogTrenera(korisnickoImeTrenera);
    if (brojOtkazanihPersonalnih > 0)
    {
        std::cout << "Automatski otkazano budućih personalnih treninga: "
                  << brojOtkazanihPersonalnih << ".\n";
    }
}

void UpravljanjeZaposlenima::prikaziMeniUpravljanjaNalozima(
    KorisnickiNalog& prijavljeniNalog,
    const std::filesystem::path& putanjaNalozi,
    const std::filesystem::path& putanjaZaposleni)
{
    if (prijavljeniNalog.getUloga() != "uprava")
    {
        std::cout << "Greška: nemate pristup upravljanju nalozima zaposlenih.\n";
        return;
    }

    while (true)
    {
        if (prijavljeniNalog.getUloga() != "uprava")
        {
            break;
        }

        prikaziListuZaposlenih(putanjaNalozi, putanjaZaposleni);

        int izbor = unos::prikaziMeni(
            "Upravljanje nalozima zaposlenih",
            {
                "Kreiranje novog naloga zaposlenog",
                "Izmjena postojećeg naloga zaposlenog",
                "Aktivacija / deaktivacija naloga zaposlenog"
            },
            "Povratak u glavni meni");

        if (izbor == 0)
        {
            break;
        }

        dogadjaji::obradiVremenskeDogadjaje();

        if (izbor == 1)
        {
            kreirajNalogZaposlenog(putanjaNalozi, putanjaZaposleni);
        }
        else if (izbor == 2)
        {
            izmijeniNalogZaposlenog(prijavljeniNalog, putanjaNalozi, putanjaZaposleni);
        }
        else if (izbor == 3)
        {
            promijeniStatusNalogaZaposlenog(prijavljeniNalog, putanjaNalozi, putanjaZaposleni);
        }
    }
}
