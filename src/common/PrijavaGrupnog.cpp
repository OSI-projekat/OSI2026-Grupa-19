#include "PrijavaGrupnog.h"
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
            throw std::invalid_argument("Neispravan " + nazivPolja + " u prijavi grupnog treninga.");
        }

        std::size_t procitano = 0;
        int vrijednost = std::stoi(tekst, &procitano);
        if (procitano != tekst.size() || vrijednost <= 0)
        {
            throw std::invalid_argument("Neispravan " + nazivPolja + " u prijavi grupnog treninga.");
        }
        return vrijednost;
    }

    bool jeValidanStatus(const std::string& status)
    {
        return status == "prijavljen" ||
               status == "odjavljen" ||
               status == "prisutan" ||
               status == "odsutan";
    }
}

PrijavaGrupnog::PrijavaGrupnog()
    : id(0),
      treningId(0),
      clanId(0),
      vrijemePrijave(0),
      status("prijavljen")
{
}

PrijavaGrupnog::PrijavaGrupnog(int id,
                               int treningId,
                               int clanId,
                               std::time_t vrijemePrijave,
                               const std::string& status)
    : id(0),
      treningId(0),
      clanId(0),
      vrijemePrijave(0),
      status("prijavljen")
{
    this->setId(id);
    this->setTreningId(treningId);
    this->setClanId(clanId);
    this->setVrijemePrijave(vrijemePrijave);
    this->setStatus(status);
}

int PrijavaGrupnog::getId() const
{
    return this->id;
}

int PrijavaGrupnog::getTreningId() const
{
    return this->treningId;
}

int PrijavaGrupnog::getClanId() const
{
    return this->clanId;
}

std::time_t PrijavaGrupnog::getVrijemePrijave() const
{
    return this->vrijemePrijave;
}

const std::string& PrijavaGrupnog::getStatus() const
{
    return this->status;
}

void PrijavaGrupnog::setId(int noviId)
{
    if (noviId <= 0)
    {
        throw std::invalid_argument("ID prijave mora biti pozitivan broj.");
    }
    this->id = noviId;
}

void PrijavaGrupnog::setTreningId(int noviTreningId)
{
    if (noviTreningId <= 0)
    {
        throw std::invalid_argument("ID grupnog treninga mora biti pozitivan broj.");
    }
    this->treningId = noviTreningId;
}

void PrijavaGrupnog::setClanId(int noviClanId)
{
    if (noviClanId <= 0)
    {
        throw std::invalid_argument("ID člana mora biti pozitivan broj.");
    }
    this->clanId = noviClanId;
}

void PrijavaGrupnog::setVrijemePrijave(std::time_t novoVrijemePrijave)
{
    if (novoVrijemePrijave <= 0)
    {
        throw std::invalid_argument("Vrijeme prijave nije ispravno.");
    }
    this->vrijemePrijave = novoVrijemePrijave;
}

void PrijavaGrupnog::setStatus(const std::string& noviStatus)
{
    if (!jeValidanStatus(noviStatus))
    {
        throw std::invalid_argument("Neispravan status prijave: " + noviStatus);
    }
    this->status = noviStatus;
}

std::string PrijavaGrupnog::uRed() const
{
    return FormatPodatka::spojiRed({
        std::to_string(this->id),
        std::to_string(this->treningId),
        std::to_string(this->clanId),
        vrijeme::formatirajVrijeme(this->vrijemePrijave),
        this->status
    });
}

PrijavaGrupnog PrijavaGrupnog::izReda(const std::string& linija)
{
    std::vector<std::string> polja = FormatPodatka::razdvojiRed(linija);
    if (polja.size() != 5)
    {
        throw std::invalid_argument("Neispravan format reda za prijavu grupnog treninga.");
    }

    std::time_t vrijemePrijave = 0;
    if (!vrijeme::parsirajVrijeme(polja[3], vrijemePrijave))
    {
        throw std::invalid_argument("Neispravan format vremena prijave: " + polja[3]);
    }

    return PrijavaGrupnog(
        procitajPozitivanBroj(polja[0], "ID prijave"),
        procitajPozitivanBroj(polja[1], "ID treninga"),
        procitajPozitivanBroj(polja[2], "ID člana"),
        vrijemePrijave,
        polja[4]);
}
