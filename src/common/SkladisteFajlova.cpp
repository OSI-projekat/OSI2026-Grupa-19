#include "SkladisteFajlova.h"
#include "ZakljucavanjeFajla.h"

#include <fstream>
#include <stdexcept>
#include <system_error>

std::vector<std::string> SkladisteFajlova::procitajRedoveBezZakljucavanja(const std::filesystem::path& putanjaFajla)
{
    std::vector<std::string> redovi;

    std::error_code ec;
    if (!std::filesystem::exists(putanjaFajla, ec))
    {
        if (ec)
        {
            throw std::runtime_error("Greška pri provjeri fajla: " + putanjaFajla.string() +
                                     " (" + ec.message() + ")");
        }
        return redovi;
    }

    std::ifstream ulaz(putanjaFajla, std::ios::in | std::ios::binary);
    if (!ulaz.is_open())
    {
        throw std::runtime_error("Greška pri otvaranju fajla za čitanje: " + putanjaFajla.string());
    }

    std::string linija;
    while (std::getline(ulaz, linija))
    {
        if (!linija.empty() && linija.back() == '\r')
        {
            linija.pop_back();
        }

        if (!linija.empty())
        {
            redovi.push_back(linija);
        }
    }

    if (ulaz.bad())
    {
        throw std::runtime_error("Greška pri čitanju fajla: " + putanjaFajla.string());
    }

    return redovi;
}

void SkladisteFajlova::upisiRedoveAtomicnoBezZakljucavanja(const std::filesystem::path& putanjaFajla,
                                                           const std::vector<std::string>& redovi)
{
    if (putanjaFajla.has_parent_path())
    {
        std::error_code dirEc;
        std::filesystem::create_directories(putanjaFajla.parent_path(), dirEc);
        if (dirEc)
        {
            throw std::runtime_error("Greška pri kreiranju direktorijuma: " +
                                     putanjaFajla.parent_path().string() + " (" + dirEc.message() + ")");
        }
    }

    std::filesystem::path privremenaPutanja = putanjaFajla;
    privremenaPutanja += ".tmp";

    {
        std::ofstream izlaz(privremenaPutanja, std::ios::out | std::ios::trunc | std::ios::binary);
        if (!izlaz.is_open())
        {
            throw std::runtime_error("Greška pri otvaranju privremenog fajla: " + privremenaPutanja.string());
        }

        for (const std::string& red : redovi)
        {
            izlaz << red << '\n';
        }

        izlaz.flush();
        izlaz.close();

        if (!izlaz)
        {
            std::error_code ukloniEc;
            std::filesystem::remove(privremenaPutanja, ukloniEc);
            throw std::runtime_error("Greška pri upisu u privremeni fajl: " + privremenaPutanja.string());
        }
    }

    std::error_code renameEc;
    std::filesystem::rename(privremenaPutanja, putanjaFajla, renameEc);
    if (renameEc)
    {
        std::error_code ukloniEc;
        std::filesystem::remove(privremenaPutanja, ukloniEc);
        throw std::runtime_error("Greška pri zamjeni fajla: " + putanjaFajla.string() +
                                 " (" + renameEc.message() + ")");
    }
}

std::vector<std::string> SkladisteFajlova::procitajRedove(const std::filesystem::path& putanjaFajla)
{
    ZakljucavanjeFajla lock(putanjaFajla);
    return procitajRedoveBezZakljucavanja(putanjaFajla);
}

void SkladisteFajlova::upisiRedove(const std::filesystem::path& putanjaFajla,
                                   const std::vector<std::string>& redovi)
{
    ZakljucavanjeFajla lock(putanjaFajla);
    upisiRedoveAtomicnoBezZakljucavanja(putanjaFajla, redovi);
}

void SkladisteFajlova::izmijeniRedove(const std::filesystem::path& putanjaFajla,
                                      const std::function<void(std::vector<std::string>&)>& izmjena)
{
    if (!izmjena)
    {
        throw std::invalid_argument("Funkcija izmjene ne smije biti prazna.");
    }

    // Tok: zaključaj -> učitaj najnovije podatke -> izmijeni -> atomično upiši -> otključaj
    ZakljucavanjeFajla lock(putanjaFajla);
    std::vector<std::string> redovi = procitajRedoveBezZakljucavanja(putanjaFajla);
    izmjena(redovi);
    upisiRedoveAtomicnoBezZakljucavanja(putanjaFajla, redovi);
}