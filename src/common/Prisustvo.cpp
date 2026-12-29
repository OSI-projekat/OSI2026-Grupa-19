#include "Prisustvo.h"
#include "FormatPodatka.h"
#include "Vrijeme.h"

#include <cstddef>
#include <stdexcept>
#include <vector>

namespace
{
    int procitajPozitivanBroj(const std::string& tekst, const std::string& nazivPolja)
    {
        if (tekst.empty() || tekst[0] == '-')
        {
            throw std::invalid_argument("Neispravan " + nazivPolja + " u evidenciji prisustva.");
        }

        std::size_t procitano = 0;
        int vrijednost = std::stoi(tekst, &procitano);
        if (procitano != tekst.size() || vrijednost <= 0)
        {
            throw std::invalid_argument("Neispravan " + nazivPolja + " u evidenciji prisustva.");
        }
        return vrijednost;
    }

    bool jeValidanStatus(const std::string& status)
    {
        return status == "prisutan" ||
               status == "odsutan";
    }
}

Prisustvo::Prisustvo()
    : id(0),
      treningId(0),
      clanId(0),
      status("prisutan"),
      vrijemeEvidentiranja(0)
{
}

Prisustvo::Prisustvo(int id,
                     int treningId,
                     int clanId,
                     const std::string& status,
                     std::time_t vrijemeEvidentiranja)
    : id(0),
      treningId(0),
      clanId(0),
      status("prisutan"),
      vrijemeEvidentiranja(0)
{
    this->setId(id);
    this->setTreningId(treningId);
    this->setClanId(clanId);
    this->setStatus(status);
    this->setVrijemeEvidentiranja(vrijemeEvidentiranja);
}

int Prisustvo::getId() const
{
    return this->id;
}

int Prisustvo::getTreningId() const
{
    return this->treningId;
}

int Prisustvo::getClanId() const
{
    return this->clanId;
}

const std::string& Prisustvo::getStatus() const
{
    return this->status;
}

std::time_t Prisustvo::getVrijemeEvidentiranja() const
{
    return this->vrijemeEvidentiranja;
}

void Prisustvo::setId(int noviId)
{
    if (noviId <= 0)
    {
        throw std::invalid_argument("ID evidencije prisustva mora biti pozitivan broj.");
    }
    this->id = noviId;
}

void Prisustvo::setTreningId(int noviTreningId)
{
    if (noviTreningId <= 0)
    {
        throw std::invalid_argument("ID grupnog treninga mora biti pozitivan broj.");
    }
    this->treningId = noviTreningId;
}

void Prisustvo::setClanId(int noviClanId)
{
    if (noviClanId <= 0)
    {
        throw std::invalid_argument("ID člana mora biti pozitivan broj.");
    }
    this->clanId = noviClanId;
}

void Prisustvo::setStatus(const std::string& noviStatus)
{
    if (!jeValidanStatus(noviStatus))
    {
        throw std::invalid_argument("Neispravan status prisustva: " + noviStatus);
    }
    this->status = noviStatus;
}

void Prisustvo::setVrijemeEvidentiranja(std::time_t novoVrijemeEvidentiranja)
{
    if (novoVrijemeEvidentiranja <= 0)
    {
        throw std::invalid_argument("Vrijeme evidentiranja prisustva nije ispravno.");
    }
    this->vrijemeEvidentiranja = novoVrijemeEvidentiranja;
}

std::string Prisustvo::uRed() const
{
    return FormatPodatka::spojiRed({
        std::to_string(this->id),
        std::to_string(this->treningId),
        std::to_string(this->clanId),
        this->status,
        vrijeme::formatirajVrijeme(this->vrijemeEvidentiranja)
    });
}

Prisustvo Prisustvo::izReda(const std::string& linija)
{
    std::vector<std::string> polja = FormatPodatka::razdvojiRed(linija);
    if (polja.size() != 5)
    {
        throw std::invalid_argument("Neispravan format reda za evidenciju prisustva.");
    }

    int ucitaniId = procitajPozitivanBroj(polja[0], "ID evidencije prisustva");
    int ucitaniTreningId = procitajPozitivanBroj(polja[1], "ID treninga");
    int ucitaniClanId = procitajPozitivanBroj(polja[2], "ID člana");

    std::time_t ucitanoVrijeme = 0;
    if (!vrijeme::parsirajVrijeme(polja[4], ucitanoVrijeme))
    {
        throw std::invalid_argument("Neispravan format vremena evidentiranja prisustva.");
    }

    return Prisustvo(
        ucitaniId,
        ucitaniTreningId,
        ucitaniClanId,
        polja[3],
        ucitanoVrijeme
    );
}
