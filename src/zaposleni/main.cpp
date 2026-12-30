#include "Dogadjaji.h"
#include "Konfiguracija.h"
#include "Unos.h"
#include "PregledObavjestenja.h"
#include "UpravljanjeClanovima.h"
#include "UpravljanjeDostupnoscu.h"
#include "UpravljanjeGrupnimTreninzima.h"
#include "UpravljanjeIzvjestajima.h"
#include "UpravljanjeNalozima.h"
#include "UpravljanjeNapretkom.h"
#include "UpravljanjePaketima.h"
#include "UpravljanjePersonalnim.h"
#include "UpravljanjePrisustvom.h"
#include "UpravljanjeUplatama.h"
#include "UpravljanjeZamjenama.h"
#include <iostream>
#include <optional>
#include <stdexcept>
#include "ZamrzavanjeClanarine.h"

namespace
{
void prikaziMeniRecepcionera(const KorisnickiNalog &nalog)
{
    if (nalog.getUloga() != "recepcija")
    {
        std::cout << "Greška: nemate pristup meniju za recepcionera.\n";
        unos::pauziraj();
        unos::ocistiEkran();
        return;
    }

    while (true)
    {
        int izbor = unos::prikaziMeni(
            "Glavni meni - Recepcioner (" + nalog.getKorisnickoIme() + ")",
            {"Registracija novog člana",
             "Izmjena podataka i lozinke člana",
             "Evidentiranje uplate članarine",
             "Zamrzavanje članarine",
             "Prebacivanje preostalih termina kod drugog trenera"},
            "Odjava");

        if (izbor == 0)
        {
            break;
        }

        dogadjaji::obradiVremenskeDogadjaje();
        if (izbor == 1)
        {
            UpravljanjeClanovima::registrujNovogClana();
        }
        else if (izbor == 2)
        {
            UpravljanjeClanovima::izmijeniPodatkeClana();
        }
        else if (izbor == 3)
        {
            UpravljanjeUplatama::evidentirajUplatu();
        }
         else if (izbor == 4)
        {
            ZamrzavanjeClanarine::prikazi();
        }
        else if (izbor == 5)
        {
            UpravljanjeUplatama::prikaziPrebacivanjePreostalihTermina();
        }
        else
        {
            std::cout << "Ova opcija još nije dostupna.\n";
            unos::pauziraj();
            unos::ocistiEkran();
        }
    }
}

void prikaziMeniTrenera(const KorisnickiNalog &nalog)
{
    if (nalog.getUloga() != "trener")
    {
        std::cout << "Greška: nemate pristup meniju za trenera.\n";
        unos::pauziraj();
        unos::ocistiEkran();
        return;
    }

    while (true)
    {
        int izbor = unos::prikaziMeni(
            "Glavni meni - Trener (" + nalog.getKorisnickoIme() + ")",
            {"Raspored grupnih treninga",
             "Evidentiranje prisustva",
             "Zahtjevi za zamjenu trenera",
             "Dostupnost za personalne treninge",
             "Zahtjevi za personalne treninge",
             "Evidencija napretka članova",
             "Obavještenja"},
            "Odjava");

        if (izbor == 0)
        {
            break;
        }

        dogadjaji::obradiVremenskeDogadjaje();
        if (izbor == 1)
        {
            UpravljanjeGrupnimTreninzima::prikaziMeniTrenera(nalog);
        }
        else if (izbor == 2)
        {
            UpravljanjePrisustvom::prikaziMeniTrenera(nalog);
        }
        else if (izbor == 3)
        {
            UpravljanjeZamjenama::prikaziMeniTrenera(nalog);
        }
        else if (izbor == 4)
        {
            UpravljanjeDostupnoscu::prikaziMeniTrenera(nalog);
        }
        else if (izbor == 5)
        {
            UpravljanjePersonalnim::prikaziMeniTrenera(nalog);
        }
        else if (izbor == 6)
        {
            UpravljanjeNapretkom::prikaziMeniTrenera(nalog);
        }
        else if (izbor == 7)
        {
            PregledObavjestenja::prikazi(nalog.getKorisnickoIme(), "trener");
        }
        else
        {
            std::cout << "Ova opcija još nije dostupna.\n";
            unos::pauziraj();
            unos::ocistiEkran();
        }
    }
}

void prikaziMeniUprave(KorisnickiNalog &nalog)
{
    if (nalog.getUloga() != "uprava")
    {
        std::cout << "Greška: nemate pristup meniju za upravu.\n";
        unos::pauziraj();
        unos::ocistiEkran();
        return;
    }

    while (true)
    {
        if (nalog.getUloga() != "uprava")
        {
            break;
        }

        int izbor = unos::prikaziMeni(
            "Glavni meni - Uprava (" + nalog.getKorisnickoIme() + ")",
            {"Upravljanje paketima članarina",
             "Zahtjevi za zamjenu trenera",
             "Izvještaji i statistika",
             "Upravljanje nalozima zaposlenih"},
            "Odjava");

        if (izbor == 0)
        {
            break;
        }

        dogadjaji::obradiVremenskeDogadjaje();
        if (izbor == 1)
        {
            UpravljanjePaketima::prikaziMeni();
        }
        else if (izbor == 2)
        {
            UpravljanjeZamjenama::prikaziMeniUprave();
        }
        else if (izbor == 3)
        {
            UpravljanjeIzvjestajima::prikaziMeniUprave();
        }
        else if (izbor == 4)
        {
            UpravljanjeNalozima::upravljajNalozimaZaposlenih(nalog);
        }
        else
        {
            std::cout << "Ova opcija još nije dostupna.\n";
            unos::pauziraj();
            unos::ocistiEkran();
        }
    }
}

void prikaziMeniZaposlenog(KorisnickiNalog &nalog)
{
    if (nalog.getUloga() == "recepcija")
    {
        prikaziMeniRecepcionera(nalog);
    }
    else if (nalog.getUloga() == "trener")
    {
        prikaziMeniTrenera(nalog);
    }
    else if (nalog.getUloga() == "uprava")
    {
        prikaziMeniUprave(nalog);
    }
    else
    {
        std::cout << "Greška: nemate pristup Programu za zaposlene.\n";
        unos::pauziraj();
        unos::ocistiEkran();
    }
}
} // namespace

int main()
{
    unos::podesiKonzolu();
    Konfiguracija konfiguracija;
    if (!konfiguracija.ucitaj())
    {
        return 1;
    }

    unos::ocistiEkran();
    std::cout << "Aplikacija 'zaposleni' pokrenuta. Kapacitet: "
              << konfiguracija.getMaxKapacitet()
              << ", rok potvrde: "
              << konfiguracija.getRokPotvrdeMinuti()
              << " min.\n";

    try
    {
        dogadjaji::obradiVremenskeDogadjaje();
        UpravljanjeNalozima::provjeriInicijalnogAdmina();

        while (true)
        {
            int izbor = unos::prikaziMeni("Program za zaposlene", {"Prijava"}, "Izlaz");
            if (izbor == 0)
            {
                break;
            }

            dogadjaji::obradiVremenskeDogadjaje();
            std::optional<KorisnickiNalog> prijavljeni = UpravljanjeNalozima::prijaviSe("zaposleni");
            if (prijavljeni.has_value())
            {
                prikaziMeniZaposlenog(prijavljeni.value());
            }
        }
    }
    catch (const std::exception &greska)
    {
        std::cout << "\nGreška: " << greska.what() << "\n";
        return 1;
    }
    return 0;
}
