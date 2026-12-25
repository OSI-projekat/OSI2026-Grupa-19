#include "Konfiguracija.h"
#include "Dogadjaji.h"

#include <iostream>
#include <string>

int main()
{
    Konfiguracija konfiguracija;
    if (!konfiguracija.ucitaj())
    {
        return 1;
    }

    std::cout << "Aplikacija 'clanovi' pokrenuta. Kapacitet: "
              << konfiguracija.getMaxKapacitet()
              << ", rok potvrde: "
              << konfiguracija.getRokPotvrdeMinuti()
              << " min.\n";
    
    dogadjaji::obradiVremenskeDogadjaje();
    std::string izbor;
    while (true)
    {
        std::cout << "\n0 - Izlaz: ";
        if (!std::getline(std::cin, izbor) || izbor == "0")
        {
            break;
        }

        dogadjaji::obradiVremenskeDogadjaje();
    }
    return 0;
}
