#include "Konfiguracija.h"
#include "Dogadjaji.h"
#include "Unos.h"
#include <iostream>
#include <stdexcept>

int main()
{
    unos::podesiKonzolu();

    Konfiguracija konfiguracija;
    if (!konfiguracija.ucitaj())
    {
        return 1;
    }

    unos::ocistiEkran();
    std::cout << "Aplikacija 'ulaz' pokrenuta. Kapacitet: "
              << konfiguracija.getMaxKapacitet()
              << ", rok potvrde: "
              << konfiguracija.getRokPotvrdeMinuti()
              << " min.\n";

    try
    {
        dogadjaji::obradiVremenskeDogadjaje();

        while (true)
        {
            int izbor = unos::prikaziMeni("Kontrola ulaza", {"Unos broja kartice"}, "Izlaz");
            if (izbor == 0)
            {
                break;
            }

            dogadjaji::obradiVremenskeDogadjaje();
            std::cout << "Ova opcija još nije dostupna.\n";
            unos::pauziraj();
            unos::ocistiEkran();
        }
    }
    catch (const std::exception &greska)
    {
        std::cout << "\nGreška: " << greska.what() << "\n";
        return 1;
    }
    return 0;
}
