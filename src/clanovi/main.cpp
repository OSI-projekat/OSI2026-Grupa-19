#include "Konfiguracija.h"
#include "Dogadjaji.h"
#include "PregledObavjestenja.h"
#include "Unos.h"
#include "UpravljanjeClanarinama.h"
#include "UpravljanjeClanovima.h"
#include "UpravljanjeNalozima.h"
#include "UpravljanjeNapretkom.h"
#include "UpravljanjePersonalnim.h"
#include "UpravljanjePrijavamaGrupnih.h"
#include "Vrijeme.h"

#include <iostream>
#include <optional>
#include <stdexcept>

namespace
{
    int nadjiClanId(const std::string& korisnickoIme)
    {
        for (const Clan& clan : UpravljanjeClanovima::ucitajClanove())
        {
            if (clan.getKorisnickoIme() == korisnickoIme)
            {
                return clan.getId();
            }
        }
        return 0;
    }

    void prikaziMeniClana(const KorisnickiNalog& nalog)
    {
        if (nalog.getUloga() != "clan")
        {
            std::cout << "Greška: nemate pristup meniju za članove.\n";
            unos::pauziraj();
            unos::ocistiEkran();
            return;
        }

        int clanId = nadjiClanId(nalog.getKorisnickoIme());
        if (clanId == 0)
        {
            std::cout << "Greška: podaci člana nisu pronađeni u evidenciji.\n";
            unos::pauziraj();
            unos::ocistiEkran();
            return;
        }

        while (true)
        {
            dogadjaji::obradiVremenskeDogadjaje();
            std::cout << "\nČlanarina: "
                      << UpravljanjeClanarinama::opisStatusa(clanId, vrijeme::trenutnoVrijeme()) << "\n";
            int izbor = unos::prikaziMeni(
                "Glavni meni - Član (" + nalog.getKorisnickoIme() + ")",
                {
                    "Grupni treninzi",
                    "Personalni treninzi",
                    "Pregled napretka",
                    "Obavještenja"
                },
                "Odjava");

            if (izbor == 0)
            {
                break;
            }

            dogadjaji::obradiVremenskeDogadjaje();
            if (izbor == 1)
            {
                UpravljanjePrijavamaGrupnih::prikaziMeniClana(nalog);
            }
            else if (izbor == 4)
            {
                PregledObavjestenja::prikazi(std::to_string(clanId), "clan");
            }
            else if (izbor == 3)
            {
                UpravljanjeNapretkom::prikaziPregledClana(nalog);
            }
            else if (izbor == 2)
            {
                UpravljanjePersonalnim::prikaziMeniClana(nalog);
            }
            else
            {
                std::cout << "Ova opcija još nije dostupna.\n";
                unos::pauziraj();
                unos::ocistiEkran();
            }
        }
    }
}
int main()
{
    unos::podesiKonzolu();
    
    Konfiguracija konfiguracija;
    if (!konfiguracija.ucitaj())
    {
        return 1;
    }

    unos::ocistiEkran();
    std::cout << "Aplikacija 'clanovi' pokrenuta. Kapacitet: "
              << konfiguracija.getMaxKapacitet()
              << ", rok potvrde: "
              << konfiguracija.getRokPotvrdeMinuti()
              << " min.\n";
    
    try
    {
        dogadjaji::obradiVremenskeDogadjaje();

        while (true)
        {
            int izbor = unos::prikaziMeni("Program za članove", {"Prijava"}, "Izlaz");
            if (izbor == 0)
            {
                break;
            }

            dogadjaji::obradiVremenskeDogadjaje();
            std::optional<KorisnickiNalog> prijavljeni = UpravljanjeNalozima::prijaviSe("clanovi");
            if (prijavljeni.has_value())
            {
                prikaziMeniClana(prijavljeni.value());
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
