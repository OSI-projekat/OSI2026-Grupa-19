#include "Konfiguracija.h"

#include <iostream>

int main()
{
    Konfiguracija konfiguracija;
    if (!konfiguracija.ucitaj())
    {
        return 1;
    }

    std::cout << "Aplikacija 'zaposleni' pokrenuta. Kapacitet: "
              << konfiguracija.getMaxKapacitet()
              << ", rok potvrde: "
              << konfiguracija.getRokPotvrdeMinuti()
              << " min.\n";

    return 0;
}
