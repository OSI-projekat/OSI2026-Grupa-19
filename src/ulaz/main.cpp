#include "Konfiguracija.h"
#include "Dogadjaji.h"
#include "Unos.h"
#include <iostream>
#include <stdexcept>
#include "UpravljanjePosjetama.h"
#include <string>

int main()
{
    unos::podesiKonzolu();

    Konfiguracija konfiguracija;
    if (!konfiguracija.ucitaj())
    {
        return 1;
    }

        int kapacitet = konfiguracija.getMaxKapacitet();

    try
    {
        while (true)
        {
            dogadjaji::obradiVremenskeDogadjaje();

            unos::ocistiEkran();
            std::cout << "=== Kontrola ulaza ===\n";
            std::cout << "Prisutno: " << UpravljanjePosjetama::brojPrisutnih() << " / " << kapacitet << "\n\n";

            std::string kartica = unos::unesiTekst("Unesite broj kartice (0 za izlaz): ");
            if (kartica == "0")
            {
                break;
            }

            dogadjaji::obradiVremenskeDogadjaje();
            std::cout << "\n" << UpravljanjePosjetama::obradiKarticu(kartica, kapacitet) << "\n";
            std::cout << "Prisutno: " << UpravljanjePosjetama::brojPrisutnih() << " / " << kapacitet << "\n";
            unos::pauziraj();
        }
    }
    catch (const std::exception &greska)
    {
        std::cout << "\nGreška: " << greska.what() << "\n";
        return 1;
    }

    return 0;
}

