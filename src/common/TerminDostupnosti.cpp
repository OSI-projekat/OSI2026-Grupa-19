#include "TerminDostupnosti.h"
#include "FormatPodatka.h"
#include "Vrijeme.h"

#include <cstddef>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace
{
    int procitajPozitivanBroj(const std::string& tekst, const std::string& nazivPolja)
    {
        if (tekst.empty() || tekst[0] == '-')
        {
            throw std::invalid_argument("Neispravan " + nazivPolja + " u terminu dostupnosti.");
        }

        std::size_t procitano = 0;
        int vrijednost = std::stoi(tekst, &procitano);
        if (procitano != tekst.size() || vrijednost <= 0)
        {
            throw std::invalid_argument("Neispravan " + nazivPolja + " u terminu dostupnosti.");
        }
        return vrijednost;
    }

    bool jeValidanStatus(const std::string& status)
    {
        return status == "slobodan" ||
               status == "zauzet" ||
               status == "uklonjen";
    }

    std::time_t normalizujDatum(std::time_t datum)
    {
        std::time_t rezultat = 0;
        if (!vrijeme::parsirajDatum(vrijeme::formatirajDatum(datum), rezultat))
        {
            throw std::invalid_argument("Neispravan datum termina dostupnosti.");
        }
        return rezultat;
    }

    std::string formatirajSatIMinut(std::time_t vrijeme)
    {
        std::tm* lokalno = std::localtime(&vrijeme);
        if (lokalno == nullptr)
        {
            throw std::runtime_error("Neispravno vrijeme termina dostupnosti.");
        }
        std::ostringstream tok;
        tok << std::put_time(lokalno, "%H:%M");
        return tok.str();
    }
}

TerminDostupnosti::TerminDostupnosti()
    : id(0),
      trenerId(),
      datum(0),
      vrijemePocetka(0),
      vrijemeKraja(0),
      status("slobodan")
{
}

TerminDostupnosti::TerminDostupnosti(int id,
                                     const std::string& trenerId,
                                     std::time_t datum,
                                     std::time_t vrijemePocetka,
                                     std::time_t vrijemeKraja,
                                     const std::string& status)
    : id(0),
      trenerId(),
      datum(0),
      vrijemePocetka(0),
      vrijemeKraja(0),
      status("slobodan")
{
    this->setId(id);
    this->setTrenerId(trenerId);
    this->setVrijemeTermina(datum, vrijemePocetka, vrijemeKraja);
    this->setStatus(status);
}

int TerminDostupnosti::getId() const
{
    return this->id;
}

const std::string& TerminDostupnosti::getTrenerId() const
{
    return this->trenerId;
}

std::time_t TerminDostupnosti::getDatum() const
{
    return this->datum;
}

std::time_t TerminDostupnosti::getVrijemePocetka() const
{
    return this->vrijemePocetka;
}

std::time_t TerminDostupnosti::getVrijemeKraja() const
{
    return this->vrijemeKraja;
}

const std::string& TerminDostupnosti::getStatus() const
{
    return this->status;
}

void TerminDostupnosti::setId(int noviId)
{
    if (noviId <= 0)
    {
        throw std::invalid_argument("ID termina dostupnosti mora biti pozitivan broj.");
    }
    this->id = noviId;
}

void TerminDostupnosti::setTrenerId(const std::string& noviTrenerId)
{
    if (noviTrenerId.empty())
    {
        throw std::invalid_argument("Identifikator trenera ne smije biti prazan.");
    }
    this->trenerId = noviTrenerId;
}

void TerminDostupnosti::setVrijemeTermina(std::time_t noviDatum,
                                        std::time_t novoVrijemePocetka,
                                        std::time_t novoVrijemeKraja)
{
    if (noviDatum <= 0 || novoVrijemePocetka <= 0 || novoVrijemeKraja <= 0)
    {
        throw std::invalid_argument("Datum i vrijeme termina dostupnosti nisu ispravni.");
    }
    if (!vrijeme::istiDan(noviDatum, novoVrijemePocetka) ||
        !vrijeme::istiDan(noviDatum, novoVrijemeKraja))
    {
        throw std::invalid_argument("Početak i kraj termina moraju biti istog datuma.");
    }
    if (novoVrijemeKraja <= novoVrijemePocetka)
    {
        throw std::invalid_argument("Vrijeme kraja mora biti nakon vremena početka.");
    }

    this->datum = normalizujDatum(noviDatum);
    this->vrijemePocetka = novoVrijemePocetka;
    this->vrijemeKraja = novoVrijemeKraja;
}

void TerminDostupnosti::setStatus(const std::string& noviStatus)
{
    if (!jeValidanStatus(noviStatus))
    {
        throw std::invalid_argument("Neispravan status termina dostupnosti: " + noviStatus);
    }
    this->status = noviStatus;
}

std::string TerminDostupnosti::uRed() const
{
    return FormatPodatka::spojiRed({
        std::to_string(this->id),
        this->trenerId,
        vrijeme::formatirajDatum(this->datum),
        formatirajSatIMinut(this->vrijemePocetka),
        formatirajSatIMinut(this->vrijemeKraja),
        this->status
    });
}

TerminDostupnosti TerminDostupnosti::izReda(const std::string& linija)
{
    std::vector<std::string> polja = FormatPodatka::razdvojiRed(linija);
    if (polja.size() != 6)
    {
        throw std::invalid_argument("Neispravan format reda za termin dostupnosti.");
    }

    int ucitaniId = procitajPozitivanBroj(polja[0], "ID termina");
    std::time_t ucitaniDatum = 0;
    if (!vrijeme::parsirajDatum(polja[2], ucitaniDatum))
    {
        throw std::invalid_argument("Neispravan format datuma u terminu dostupnosti.");
    }

    std::time_t ucitaniPocetak = 0;
    if (!vrijeme::parsirajVrijeme(polja[2] + " " + polja[3], ucitaniPocetak))
    {
        throw std::invalid_argument("Neispravan format vremena početka u terminu dostupnosti.");
    }

    std::time_t ucitaniKraj = 0;
    if (!vrijeme::parsirajVrijeme(polja[2] + " " + polja[4], ucitaniKraj))
    {
        throw std::invalid_argument("Neispravan format vremena kraja u terminu dostupnosti.");
    }

    return TerminDostupnosti(
        ucitaniId,
        polja[1],
        ucitaniDatum,
        ucitaniPocetak,
        ucitaniKraj,
        polja[5]
    );
}
