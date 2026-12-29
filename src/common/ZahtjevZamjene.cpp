#include "ZahtjevZamjene.h"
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
            throw std::invalid_argument("Neispravan " + nazivPolja + " u zahtjevu za zamjenu.");
        }

        std::size_t procitano = 0;
        int vrijednost = std::stoi(tekst, &procitano);
        if (procitano != tekst.size() || vrijednost <= 0)
        {
            throw std::invalid_argument("Neispravan " + nazivPolja + " u zahtjevu za zamjenu.");
        }
        return vrijednost;
    }

    bool jeValidanStatus(const std::string& status)
    {
        return status == "otvoren" ||
               status == "prihvacen" ||
               status == "povucen" ||
               status == "istekao";
    }
}

ZahtjevZamjene::ZahtjevZamjene(int idZahtjeva,
                               int noviTreningId,
                               const std::string& noviOriginalniTrenerId,
                               std::time_t novoVrijemeKreiranja,
                               const std::string& noviRazlog,
                               const std::string& noviStatus,
                               const std::string& noviZamjenskiTrenerId)
    : id(idZahtjeva),
      treningId(0),
      originalniTrenerId(),
      noviTrenerId(),
      razlog(),
      status("otvoren"),
      vrijemeKreiranja(0)
{
    if (idZahtjeva <= 0)
    {
        throw std::invalid_argument("ID zahtjeva za zamjenu mora biti pozitivan broj.");
    }

    this->setTreningId(noviTreningId);
    this->setOriginalniTrenerId(noviOriginalniTrenerId);
    this->setVrijemeKreiranja(novoVrijemeKreiranja);
    this->setRazlog(noviRazlog);
    this->setNoviTrenerId(noviZamjenskiTrenerId);
    this->setStatus(noviStatus);
}

int ZahtjevZamjene::getId() const
{
    return this->id;
}

int ZahtjevZamjene::getTreningId() const
{
    return this->treningId;
}

const std::string& ZahtjevZamjene::getOriginalniTrenerId() const
{
    return this->originalniTrenerId;
}

const std::string& ZahtjevZamjene::getNoviTrenerId() const
{
    return this->noviTrenerId;
}

const std::string& ZahtjevZamjene::getRazlog() const
{
    return this->razlog;
}

const std::string& ZahtjevZamjene::getStatus() const
{
    return this->status;
}

std::time_t ZahtjevZamjene::getVrijemeKreiranja() const
{
    return this->vrijemeKreiranja;
}

void ZahtjevZamjene::setTreningId(int noviTreningId)
{
    if (noviTreningId <= 0)
    {
        throw std::invalid_argument("ID grupnog treninga mora biti pozitivan broj.");
    }
    this->treningId = noviTreningId;
}

void ZahtjevZamjene::setOriginalniTrenerId(const std::string& noviOriginalniTrenerId)
{
    if (noviOriginalniTrenerId.empty())
    {
        throw std::invalid_argument("Korisničko ime originalnog trenera ne smije biti prazno.");
    }
    this->originalniTrenerId = noviOriginalniTrenerId;
}

void ZahtjevZamjene::setNoviTrenerId(const std::string& noviZamjenskiTrenerId)
{
    if (this->status == "prihvacen" && noviZamjenskiTrenerId.empty())
    {
        throw std::invalid_argument("Korisničko ime novog trenera ne smije biti prazno kada je zahtjev prihvaćen.");
    }
    this->noviTrenerId = noviZamjenskiTrenerId;
}

void ZahtjevZamjene::setRazlog(const std::string& noviRazlog)
{
    this->razlog = noviRazlog;
}

void ZahtjevZamjene::setStatus(const std::string& noviStatus)
{
    if (!jeValidanStatus(noviStatus))
    {
        throw std::invalid_argument("Neispravan status zahtjeva za zamjenu: " + noviStatus);
    }
    if (noviStatus == "prihvacen" && this->noviTrenerId.empty())
    {
        throw std::invalid_argument("Zahtjev sa statusom 'prihvacen' mora imati definisanog novog trenera.");
    }
    this->status = noviStatus;
}

void ZahtjevZamjene::setVrijemeKreiranja(std::time_t novoVrijemeKreiranja)
{
    if (novoVrijemeKreiranja <= 0)
    {
        throw std::invalid_argument("Vrijeme kreiranja zahtjeva nije ispravno.");
    }
    this->vrijemeKreiranja = novoVrijemeKreiranja;
}

std::string ZahtjevZamjene::uRed() const
{
    return FormatPodatka::spojiRed({
        std::to_string(this->id),
        std::to_string(this->treningId),
        this->originalniTrenerId,
        this->noviTrenerId,
        this->razlog,
        this->status,
        vrijeme::formatirajVrijeme(this->vrijemeKreiranja)
    });
}

ZahtjevZamjene ZahtjevZamjene::izReda(const std::string& linija)
{
    std::vector<std::string> polja = FormatPodatka::razdvojiRed(linija);
    if (polja.size() != 7)
    {
        throw std::invalid_argument("Neispravan format reda za zahtjev za zamjenu.");
    }

    std::time_t vrijemeKreiranja = 0;
    if (!vrijeme::parsirajVrijeme(polja[6], vrijemeKreiranja))
    {
        throw std::invalid_argument("Neispravan format vremena kreiranja zahtjeva: " + polja[6]);
    }

    return ZahtjevZamjene(
        procitajPozitivanBroj(polja[0], "ID zahtjeva"),
        procitajPozitivanBroj(polja[1], "ID treninga"),
        polja[2],
        vrijemeKreiranja,
        polja[4],
        polja[5],
        polja[3]);
}
