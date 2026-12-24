#include "Konfiguracija.h"

#include <cstddef>
#include <fstream>
#include <iostream>
#include <stdexcept>

// Pomocne funkcije
namespace
{
std::string trim(const std::string &tekst)
{
    const std::string bjeline = " \t\r\n";
    std::size_t pocetak = tekst.find_first_not_of(bjeline);
    if (pocetak == std::string::npos)
    {
        return "";
    }

    std::size_t kraj = tekst.find_last_not_of(bjeline);
    return tekst.substr(pocetak, kraj - pocetak + 1);
}

bool parsirajPozitivanBroj(const std::string &tekst, int &rezultat)
{
    if (tekst.empty())
    {
        return false;
    }

    try
    {
        std::size_t obradjenoZnakova = 0;
        int vrijednost = std::stoi(tekst, &obradjenoZnakova);
        if (obradjenoZnakova != tekst.size() || vrijednost <= 0)
        {
            return false;
        }

        rezultat = vrijednost;
        return true;
    }
    catch (const std::invalid_argument &)
    {
        return false;
    }
    catch (const std::out_of_range &)
    {
        return false;
    }
}
}

Konfiguracija::Konfiguracija() : maxKapacitet(0), rokPotvrdeMinuti(0) {}

bool Konfiguracija::ucitaj(const std::string &putanja)
{
    std::ifstream ulazFajl(putanja);
    if (!ulazFajl.is_open())
    {
        std::cerr << "Greška: Konfiguracioni fajl nije pronađen ili se ne može otvoriti ("
                  << putanja << ").\n";
        return false;
    }

    int ucitaniKapacitet = 0;
    int ucitaniRok = 0;
    bool imaKapacitet = false;
    bool imaRok = false;

    std::string linija;
    int brojLinije = 0;

    while (std::getline(ulazFajl, linija))
    {
        brojLinije++;
        std::string ociscena = trim(linija);

        if (ociscena.empty() || ociscena[0] == '#')
        {
            continue;
        }

        std::size_t pozicijaJednako = ociscena.find('=');
        if (pozicijaJednako == std::string::npos)
        {
            std::cerr << "Greška: Neispravan format u konfiguracionom fajlu na liniji "
                      << brojLinije << ".\n";
            return false;
        }

        std::string kljuc = trim(ociscena.substr(0, pozicijaJednako));
        std::string vrijednost = trim(ociscena.substr(pozicijaJednako + 1));

        if (kljuc == "max_kapacitet")
        {
            if (imaKapacitet)
            {
                std::cerr << "Greška: Dupliran parametar 'max_kapacitet' na liniji "
                          << brojLinije << ".\n";
                return false;
            }

            if (!parsirajPozitivanBroj(vrijednost, ucitaniKapacitet))
            {
                std::cerr << "Greška: Neispravna vrijednost za 'max_kapacitet' na liniji "
                          << brojLinije << " (očekuje se pozitivan cijeli broj).\n";
                return false;
            }

            imaKapacitet = true;
        }
        else if (kljuc == "rok_potvrde_liste_cekanja_minuti")
        {
            if (imaRok)
            {
                std::cerr << "Greška: Dupliran parametar 'rok_potvrde_liste_cekanja_minuti' na liniji "
                          << brojLinije << ".\n";
                return false;
            }

            if (!parsirajPozitivanBroj(vrijednost, ucitaniRok))
            {
                std::cerr << "Greška: Neispravna vrijednost za 'rok_potvrde_liste_cekanja_minuti' na liniji "
                          << brojLinije << " (očekuje se pozitivan cijeli broj).\n";
                return false;
            }

            imaRok = true;
        }
        else
        {
            std::cerr << "Greška: Nepoznat parametar '" << kljuc
                      << "' na liniji " << brojLinije << ".\n";
            return false;
        }
    }

    if (!imaKapacitet)
    {
        std::cerr << "Greška: Nedostaje obavezni parametar 'max_kapacitet' u konfiguracionom fajlu.\n";
        return false;
    }

    if (!imaRok)
    {
        std::cerr << "Greška: Nedostaje obavezni parametar 'rok_potvrde_liste_cekanja_minuti' u konfiguracionom fajlu.\n";
        return false;
    }

    // Vrijednosti se upisuju tek nakon uspješne validacije cijelog fajla
    this->maxKapacitet = ucitaniKapacitet;
    this->rokPotvrdeMinuti = ucitaniRok;
    return true;
}

int Konfiguracija::getMaxKapacitet() const
{
    return this->maxKapacitet;
}

int Konfiguracija::getRokPotvrdeMinuti() const
{
    return this->rokPotvrdeMinuti;
}

void Konfiguracija::setMaxKapacitet(int noviMaxKapacitet)
{
    this->maxKapacitet = noviMaxKapacitet;
}

void Konfiguracija::setRokPotvrdeMinuti(int noviRokPotvrdeMinuti)
{
    this->rokPotvrdeMinuti = noviRokPotvrdeMinuti;
}
