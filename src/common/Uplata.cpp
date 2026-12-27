#include "Uplata.h"
#include "FormatPodatka.h"
#include "Vrijeme.h"

#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace
{
    int procitajCijeliBroj(const std::string& tekst)
    {
        std::size_t procitano = 0;
        int vrijednost = std::stoi(tekst, &procitano);
        if (procitano != tekst.size())
        {
            throw std::invalid_argument("Neispravan cijeli broj u fajlu uplata.");
        }
        return vrijednost;
    }

    double procitajIznos(const std::string& tekst)
    {
        std::size_t procitano = 0;
        double vrijednost = std::stod(tekst, &procitano);
        if (procitano != tekst.size() || !(vrijednost > 0))
        {
            throw std::invalid_argument("Neispravan iznos u fajlu uplata.");
        }
        return vrijednost;
    }
}

Uplata::Uplata()
    : id(0),
      clanarinaId(0),
      clanId(0),
      iznos(0),
      vrijeme(0)
{
}

Uplata::Uplata(int id,
               int clanarinaId,
               int clanId,
               double iznos,
               std::time_t vrijeme,
               const std::string& opis)
    : id(id),
      clanarinaId(clanarinaId),
      clanId(clanId),
      iznos(iznos),
      vrijeme(vrijeme),
      opis(opis)
{
    if (this->id <= 0 || this->clanarinaId <= 0 || this->clanId <= 0 || !(this->iznos > 0))
    {
        throw std::invalid_argument("Neispravni podaci o uplati.");
    }
}

int Uplata::getId() const { return this->id; }
int Uplata::getClanarinaId() const { return this->clanarinaId; }
int Uplata::getClanId() const { return this->clanId; }
double Uplata::getIznos() const { return this->iznos; }
std::time_t Uplata::getVrijeme() const { return this->vrijeme; }
const std::string& Uplata::getOpis() const { return this->opis; }

std::string Uplata::uRed() const
{
    std::ostringstream iznosTekst;
    iznosTekst << std::fixed << std::setprecision(2) << this->iznos;
    std::string vrijemeTekst = this->vrijeme == 0
        ? ""
        : vrijeme::formatirajVrijeme(this->vrijeme);

    return FormatPodatka::spojiRed({
        std::to_string(this->id),
        std::to_string(this->clanarinaId),
        std::to_string(this->clanId),
        iznosTekst.str(),
        vrijemeTekst,
        this->opis
    });
}

Uplata Uplata::izReda(const std::string& linija)
{
    std::vector<std::string> polja = FormatPodatka::razdvojiRed(linija);
    if (polja.size() != 6)
    {
        throw std::invalid_argument("Neispravan format reda za uplatu.");
    }

    std::time_t vrijeme = 0;
    if (!polja[4].empty() && !vrijeme::parsirajVrijeme(polja[4], vrijeme))
    {
        throw std::invalid_argument("Neispravno vrijeme u uplati.");
    }

    return Uplata(
        procitajCijeliBroj(polja[0]),
        procitajCijeliBroj(polja[1]),
        procitajCijeliBroj(polja[2]),
        procitajIznos(polja[3]),
        vrijeme,
        polja[5]);
}
