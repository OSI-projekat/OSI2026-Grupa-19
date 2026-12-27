#include "UpravljanjePaketima.h"
#include "Dogadjaji.h"
#include "SkladisteFajlova.h"
#include "Unos.h"

#include <functional>
#include <iomanip>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>

namespace
{
    std::string opisCijene(double cijena)
    {
        std::ostringstream tok;
        tok << std::fixed << std::setprecision(2) << cijena << " KM";
        return tok.str();
    }

    std::string opisKolicine(const Paket& paket)
    {
        std::string broj = std::to_string(paket.getKolicina());
        if (paket.getTip() == "trajanje")
        {
            return "trajanje (dana): " + broj;
        }
        if (paket.getTip() == "dolasci")
        {
            return "broj dolazaka: " + broj;
        }
        return "broj personalnih termina: " + broj;
    }

    std::string opisPaketa(const Paket& paket)
    {
        std::string dobaDana = (paket.getSatOd() == 0 && paket.getSatDo() == 24)
            ? "cijeli dan"
            : std::to_string(paket.getSatOd()) + "-" + std::to_string(paket.getSatDo()) + " h";

        return paket.getNaziv() + " | " + opisCijene(paket.getCijena()) + " | " + opisKolicine(paket) + " | " + dobaDana + " | grupni treninzi: " + (paket.imaGrupneTreninge() ? "da" : "ne");
    }

    std::string unesiTip()
    {
        int izbor = unos::unesiCijeliBroj(
            "Tip paketa (1 - vremensko trajanje, 2 - broj dolazaka, 3 - personalni treninzi): ", 1, 3);
        if (izbor == 1)
        {
            return "trajanje";
        }
        if (izbor == 2)
        {
            return "dolasci";
        }
        return "personalni";
    }

    int unesiKolicinu(const std::string& tip)
    {
        if (tip == "trajanje")
        {
            return unos::unesiCijeliBroj("Trajanje u danima: ", 1, 1000);
        }
        if (tip == "dolasci")
        {
            return unos::unesiCijeliBroj("Broj dolazaka: ", 1, 1000);
        }
        return unos::unesiCijeliBroj("Broj personalnih termina: ", 1, 1000);
    }

    double unesiCijenu()
    {
        return unos::unesiDecimalniBroj("Cijena u KM (npr. 49,50): ", 0.01, 100000);
    }

    void unesiDobaDana(int& satOd, int& satDo)
    {
        std::cout << "Dozvoljeno doba dana (za cijeli dan unesite 0 i 24).\n";
        while (true)
        {
            satOd = unos::unesiCijeliBroj("Od koliko sati: ", 0, 23);
            satDo = unos::unesiCijeliBroj("Do koliko sati: ", 1, 24);
            if (satOd < satDo)
            {
                return;
            }
            std::cout << "Greška: početak mora biti prije kraja. Unesite ponovo.\n";
        }
    }

    bool unesiGrupneTreninge()
    {
        return unos::unesiCijeliBroj("Uključuje grupne treninge (1 - da, 0 - ne): ", 0, 1) == 1;
    }

    bool izmijeniPaket(const std::filesystem::path& putanja, int id, const std::function<void(Paket&)>& izmjena)
    {
        bool izmijenjen = false;
        SkladisteFajlova::izmijeniRedove(putanja, [&](std::vector<std::string>& redovi)
        {
            for (std::string& red : redovi)
            {
                Paket paket = Paket::izReda(red);
                if (paket.getId() == id && paket.jeAktivan())
                {
                    izmjena(paket);
                    red = paket.uRed();
                    izmijenjen = true;
                    break;
                }
            }
        });
        return izmijenjen;
    }

    void ispisiPakete(const std::filesystem::path& putanja)
    {
        std::vector<Paket> paketi = UpravljanjePaketima::ucitajPakete(putanja);

        std::cout << "\n=== Paketi ===\n";
        if (paketi.empty())
        {
            std::cout << "Nema unesenih paketa.\n";
            return;
        }

        for (const Paket& paket : paketi)
        {
            std::cout << "ID " << paket.getId() << " | " << opisPaketa(paket) << " | status: " << (paket.jeAktivan() ? "aktivan" : "neaktivan") << "\n";
        }
    }

    std::optional<Paket> izaberiAktivanPaket(const std::filesystem::path& putanja, const std::string& naslov)
    {
        std::vector<Paket> paketi = UpravljanjePaketima::ucitajAktivnePakete(putanja);
        if (paketi.empty())
        {
            std::cout << "Nema aktivnih paketa.\n";
            return std::nullopt;
        }

        std::vector<std::string> opcije;
        for (const Paket& paket : paketi)
        {
            opcije.push_back(opisPaketa(paket));
        }

        int izbor = unos::prikaziMeni(naslov, opcije, "Povratak");
        if (izbor == 0)
        {
            return std::nullopt;
        }
        return paketi[static_cast<std::size_t>(izbor - 1)];
    }

    void dodajPaket(const std::filesystem::path& putanja)
    {
        std::cout << "\n=== Dodavanje paketa ===\n";
        std::string naziv = unos::unesiTekst("Naziv: ");
        double cijena = unesiCijenu();
        std::string tip = unesiTip();
        int kolicina = unesiKolicinu(tip);
        int satOd = 0;
        int satDo = 24;
        unesiDobaDana(satOd, satDo);
        bool grupni = unesiGrupneTreninge();

        // Pravi ID se određuje tek pri upisu, dok je fajl zaključan
        Paket pregled(1, naziv, cijena, tip, kolicina, satOd, satDo, grupni);
        std::cout << "\nNovi paket: " << opisPaketa(pregled) << "\n";
        if (unos::unesiCijeliBroj("Sačuvati paket (1 - da, 0 - ne): ", 0, 1) == 0)
        {
            std::cout << "Paket nije sačuvan.\n";
            return;
        }

        SkladisteFajlova::izmijeniRedove(putanja, [&](std::vector<std::string>& redovi)
        {
            int najveciId = 0;
            for (const std::string& red : redovi)
            {
                int id = Paket::izReda(red).getId();
                if (id > najveciId)
                {
                    najveciId = id;
                }
            }

            Paket novi(najveciId + 1, naziv, cijena, tip, kolicina, satOd, satDo, grupni);
            redovi.push_back(novi.uRed());
        });

        std::cout << "Paket je uspješno sačuvan.\n";
    }

    void izmijeniPodatkePaketa(const std::filesystem::path& putanja)
    {
        std::optional<Paket> izabrani = izaberiAktivanPaket(putanja, "Izaberite paket za izmjenu");
        if (!izabrani.has_value())
        {
            return;
        }

        int izbor = unos::prikaziMeni(
            "Šta mijenjate?",
            {"Naziv", "Cijena", "Tip i trajanje ili broj dolazaka", "Dozvoljeno doba dana", "Pravo na grupne treninge"},
            "Povratak");
        if (izbor == 0)
        {
            return;
        }

        std::function<void(Paket&)> izmjena;
        if (izbor == 1)
        {
            std::string naziv = unos::unesiTekst("Novi naziv: ");
            izmjena = [naziv](Paket& paket) { paket.setNaziv(naziv); };
        }
        else if (izbor == 2)
        {
            double cijena = unesiCijenu();
            izmjena = [cijena](Paket& paket) { paket.setCijena(cijena); };
        }
        else if (izbor == 3)
        {
            std::string tip = unesiTip();
            int kolicina = unesiKolicinu(tip);
            izmjena = [tip, kolicina](Paket& paket)
            {
                paket.setTip(tip);
                paket.setKolicina(kolicina);
            };
        }
        else if (izbor == 4)
        {
            int satOd = 0;
            int satDo = 24;
            unesiDobaDana(satOd, satDo);
            izmjena = [satOd, satDo](Paket& paket) { paket.setDobaDana(satOd, satDo); };
        }
        else
        {
            bool grupni = unesiGrupneTreninge();
            izmjena = [grupni](Paket& paket) { paket.setGrupniTreninzi(grupni); };
        }

        if (izmijeniPaket(putanja, izabrani->getId(), izmjena))
        {
            std::cout << "Izmjena je sačuvana i važi za buduće uplate. "
                      << "Već kupljene članarine ostaju po starim uslovima.\n";
        }
        else
        {
            std::cout << "Greška: paket više nije aktivan, izmjena nije sačuvana.\n";
        }
    }

    void ukloniPaket(const std::filesystem::path& putanja)
    {
        std::optional<Paket> izabrani = izaberiAktivanPaket(putanja, "Izaberite paket za uklanjanje");
        if (!izabrani.has_value())
        {
            return;
        }

        std::cout << "\nPaket: " << opisPaketa(izabrani.value()) << "\n";
        if (unos::unesiCijeliBroj("Ukloniti paket iz ponude (1 - da, 0 - ne): ", 0, 1) == 0)
        {
            std::cout << "Paket nije uklonjen.\n";
            return;
        }

        if (izmijeniPaket(putanja, izabrani->getId(), [](Paket& paket) { paket.setAktivan(false); }))
        {
            std::cout << "Paket je uklonjen iz ponude. Postojeće članarine ostaju važeće.\n";
        }
        else
        {
            std::cout << "Greška: paket je već uklonjen.\n";
        }
    }
}

std::vector<Paket> UpravljanjePaketima::ucitajPakete(const std::filesystem::path& putanja)
{
    std::vector<Paket> paketi;
    for (const std::string& red : SkladisteFajlova::procitajRedove(putanja))
    {
        paketi.push_back(Paket::izReda(red));
    }
    return paketi;
}

std::vector<Paket> UpravljanjePaketima::ucitajAktivnePakete(const std::filesystem::path& putanja)
{
    std::vector<Paket> aktivni;
    for (const Paket& paket : ucitajPakete(putanja))
    {
        if (paket.jeAktivan())
        {
            aktivni.push_back(paket);
        }
    }
    return aktivni;
}

void UpravljanjePaketima::prikaziMeni(const std::filesystem::path& putanja)
{
    while (true)
    {
        ispisiPakete(putanja);
        int izbor = unos::prikaziMeni(
            "Upravljanje paketima članarina",
            {"Dodavanje paketa", "Izmjena paketa", "Uklanjanje paketa"},
            "Povratak");
        if (izbor == 0)
        {
            return;
        }

        dogadjaji::obradiVremenskeDogadjaje();
        if (izbor == 1)
        {
            dodajPaket(putanja);
        }
        else if (izbor == 2)
        {
            izmijeniPodatkePaketa(putanja);
        }
        else
        {
            ukloniPaket(putanja);
        }
    }
}
