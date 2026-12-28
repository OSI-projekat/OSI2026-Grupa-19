#include "ListaCekanja.h"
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
            throw std::invalid_argument("Neispravan " + nazivPolja + " na listi čekanja.");
        }

        std::size_t procitano = 0;
        int vrijednost = std::stoi(tekst, &procitano);
        if (procitano != tekst.size() || vrijednost <= 0)
        {
            throw std::invalid_argument("Neispravan " + nazivPolja + " na listi čekanja.");
        }
        return vrijednost;
    }

    bool jeValidanStatus(const std::string& status)
    {
        return status == "ceka" ||
               status == "ponudjeno" ||
               status == "isteklo" ||
               status == "prihvaceno";
    }
}

ListaCekanja::ListaCekanja()
    : treningId(0),
      clanId(0),
      vrijemeDodavanja(0),
      status("ceka"),
      rokPotvrde(0)
{
}

ListaCekanja::ListaCekanja(int treningId,
                           int clanId,
                           std::time_t vrijemeDodavanja,
                           const std::string& status,
                           std::time_t rokPotvrde)
    : treningId(0),
      clanId(0),
      vrijemeDodavanja(0),
      status("ceka"),
      rokPotvrde(0)
{
    this->setTreningId(treningId);
    this->setClanId(clanId);
    this->setVrijemeDodavanja(vrijemeDodavanja);
    this->setStatus(status);
    this->setRokPotvrde(rokPotvrde);
}

int ListaCekanja::getTreningId() const
{
    return this->treningId;
}

int ListaCekanja::getClanId() const
{
    return this->clanId;
}

std::time_t ListaCekanja::getVrijemeDodavanja() const
{
    return this->vrijemeDodavanja;
}

const std::string& ListaCekanja::getStatus() const
{
    return this->status;
}

std::time_t ListaCekanja::getRokPotvrde() const
{
    return this->rokPotvrde;
}

void ListaCekanja::setTreningId(int noviTreningId)
{
    if (noviTreningId <= 0)
    {
        throw std::invalid_argument("ID grupnog treninga mora biti pozitivan broj.");
    }
    this->treningId = noviTreningId;
}

void ListaCekanja::setClanId(int noviClanId)
{
    if (noviClanId <= 0)
    {
        throw std::invalid_argument("ID člana mora biti pozitivan broj.");
    }
    this->clanId = noviClanId;
}

void ListaCekanja::setVrijemeDodavanja(std::time_t novoVrijemeDodavanja)
{
    if (novoVrijemeDodavanja <= 0)
    {
        throw std::invalid_argument("Vrijeme dodavanja na listu čekanja nije ispravno.");
    }
    this->vrijemeDodavanja = novoVrijemeDodavanja;
}

void ListaCekanja::setStatus(const std::string& noviStatus)
{
    if (!jeValidanStatus(noviStatus))
    {
        throw std::invalid_argument("Neispravan status na listi čekanja: " + noviStatus);
    }
    this->status = noviStatus;
}

void ListaCekanja::setRokPotvrde(std::time_t noviRokPotvrde)
{
    if (noviRokPotvrde < 0)
    {
        throw std::invalid_argument("Rok potvrde ne može biti negativan.");
    }
    this->rokPotvrde = noviRokPotvrde;
}

std::string ListaCekanja::uRed() const
{
    std::string rokStr = (this->rokPotvrde == 0)
        ? ""
        : vrijeme::formatirajVrijeme(this->rokPotvrde);

    return FormatPodatka::spojiRed({
        std::to_string(this->treningId),
        std::to_string(this->clanId),
        vrijeme::formatirajVrijeme(this->vrijemeDodavanja),
        this->status,
        rokStr
    });
}

ListaCekanja ListaCekanja::izReda(const std::string& linija)
{
    std::vector<std::string> polja = FormatPodatka::razdvojiRed(linija);
    if (polja.size() != 5)
    {
        throw std::invalid_argument("Neispravan format reda za listu čekanja.");
    }

    std::time_t vrijemeDodavanja = 0;
    if (!vrijeme::parsirajVrijeme(polja[2], vrijemeDodavanja))
    {
        throw std::invalid_argument("Neispravan format vremena dodavanja: " + polja[2]);
    }

    std::time_t rokPotvrde = 0;
    if (!polja[4].empty())
    {
        if (!vrijeme::parsirajVrijeme(polja[4], rokPotvrde))
        {
            throw std::invalid_argument("Neispravan format roka potvrde: " + polja[4]);
        }
    }

    return ListaCekanja(
        procitajPozitivanBroj(polja[0], "ID treninga"),
        procitajPozitivanBroj(polja[1], "ID člana"),
        vrijemeDodavanja,
        polja[3],
        rokPotvrde);
}
