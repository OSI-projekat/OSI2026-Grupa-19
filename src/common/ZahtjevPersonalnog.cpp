#include "ZahtjevPersonalnog.h"
#include "FormatPodatka.h"
#include "Vrijeme.h"

#include <cstddef>
#include <stdexcept>
#include <vector>

namespace
{
    int procitajCijeliBroj(const std::string& tekst,
                           const std::string& nazivPolja,
                           bool dozvoliNulu)
    {
        if (tekst.empty() || tekst[0] == '-')
        {
            throw std::invalid_argument("Neispravan " + nazivPolja + " u zahtjevu za personalni trening.");
        }

        std::size_t procitano = 0;
        int vrijednost = std::stoi(tekst, &procitano);
        if (procitano != tekst.size() || (!dozvoliNulu && vrijednost <= 0) || vrijednost < 0)
        {
            throw std::invalid_argument("Neispravan " + nazivPolja + " u zahtjevu za personalni trening.");
        }
        return vrijednost;
    }

    bool jeValidanStatus(const std::string& status)
    {
        return status == "na_cekanju" ||
               status == "predlozen_novi" ||
               status == "potvrdjen" ||
               status == "odbijen" ||
               status == "otkazan" ||
               status == "povucen";
    }
}

ZahtjevPersonalnog::ZahtjevPersonalnog()
    : id(0),
      clanId(0),
      trenerId(),
      terminId(0),
      predlozeniTerminId(0),
      status("na_cekanju"),
      porukaTrenera(),
      vrijemeKreiranja(0)
{
}

ZahtjevPersonalnog::ZahtjevPersonalnog(int id,
                                       int clanId,
                                       const std::string& trenerId,
                                       int terminId,
                                       int predlozeniTerminId,
                                       const std::string& status,
                                       const std::string& porukaTrenera,
                                       std::time_t vrijemeKreiranja)
    : id(0),
      clanId(0),
      trenerId(),
      terminId(0),
      predlozeniTerminId(0),
      status("na_cekanju"),
      porukaTrenera(),
      vrijemeKreiranja(0)
{
    this->setId(id);
    this->setClanId(clanId);
    this->setTrenerId(trenerId);
    this->setTerminId(terminId);
    this->setPredlozeniTerminId(predlozeniTerminId);
    this->setStatus(status);
    this->setPorukaTrenera(porukaTrenera);
    this->setVrijemeKreiranja(vrijemeKreiranja);
}

int ZahtjevPersonalnog::getId() const
{
    return this->id;
}

int ZahtjevPersonalnog::getClanId() const
{
    return this->clanId;
}

const std::string& ZahtjevPersonalnog::getTrenerId() const
{
    return this->trenerId;
}

int ZahtjevPersonalnog::getTerminId() const
{
    return this->terminId;
}

int ZahtjevPersonalnog::getPredlozeniTerminId() const
{
    return this->predlozeniTerminId;
}

const std::string& ZahtjevPersonalnog::getStatus() const
{
    return this->status;
}

const std::string& ZahtjevPersonalnog::getPorukaTrenera() const
{
    return this->porukaTrenera;
}

std::time_t ZahtjevPersonalnog::getVrijemeKreiranja() const
{
    return this->vrijemeKreiranja;
}

void ZahtjevPersonalnog::setId(int noviId)
{
    if (noviId <= 0)
    {
        throw std::invalid_argument("ID zahtjeva za personalni trening mora biti pozitivan broj.");
    }
    this->id = noviId;
}

void ZahtjevPersonalnog::setClanId(int noviClanId)
{
    if (noviClanId <= 0)
    {
        throw std::invalid_argument("ID člana mora biti pozitivan broj.");
    }
    this->clanId = noviClanId;
}

void ZahtjevPersonalnog::setTrenerId(const std::string& noviTrenerId)
{
    if (noviTrenerId.empty())
    {
        throw std::invalid_argument("Identifikator trenera ne smije biti prazan.");
    }
    this->trenerId = noviTrenerId;
}

void ZahtjevPersonalnog::setTerminId(int noviTerminId)
{
    if (noviTerminId <= 0)
    {
        throw std::invalid_argument("ID termina dostupnosti mora biti pozitivan broj.");
    }
    this->terminId = noviTerminId;
}

void ZahtjevPersonalnog::setPredlozeniTerminId(int noviPredlozeniTerminId)
{
    if (noviPredlozeniTerminId < 0)
    {
        throw std::invalid_argument("ID predloženog termina ne može biti negativan.");
    }
    this->predlozeniTerminId = noviPredlozeniTerminId;
}

void ZahtjevPersonalnog::setStatus(const std::string& noviStatus)
{
    if (!jeValidanStatus(noviStatus))
    {
        throw std::invalid_argument("Neispravan status zahtjeva za personalni trening: " + noviStatus);
    }
    this->status = noviStatus;
}

void ZahtjevPersonalnog::setPorukaTrenera(const std::string& novaPorukaTrenera)
{
    this->porukaTrenera = novaPorukaTrenera;
}

void ZahtjevPersonalnog::setVrijemeKreiranja(std::time_t novoVrijemeKreiranja)
{
    if (novoVrijemeKreiranja <= 0)
    {
        throw std::invalid_argument("Vrijeme kreiranja zahtjeva nije ispravno.");
    }
    this->vrijemeKreiranja = novoVrijemeKreiranja;
}

std::string ZahtjevPersonalnog::uRed() const
{
    return FormatPodatka::spojiRed({
        std::to_string(this->id),
        std::to_string(this->clanId),
        this->trenerId,
        std::to_string(this->terminId),
        std::to_string(this->predlozeniTerminId),
        this->status,
        this->porukaTrenera,
        vrijeme::formatirajVrijeme(this->vrijemeKreiranja)
    });
}

ZahtjevPersonalnog ZahtjevPersonalnog::izReda(const std::string& linija)
{
    std::vector<std::string> polja = FormatPodatka::razdvojiRed(linija);
    if (polja.size() != 8)
    {
        throw std::invalid_argument("Neispravan format reda za zahtjev personalnog treninga.");
    }

    int ucitaniId = procitajCijeliBroj(polja[0], "ID zahtjeva", false);
    int ucitaniClanId = procitajCijeliBroj(polja[1], "ID člana", false);
    int ucitaniTerminId = procitajCijeliBroj(polja[3], "ID termina", false);
    int ucitaniPredlozeniId = procitajCijeliBroj(polja[4], "ID predloženog termina", true);

    std::time_t ucitanoVrijeme = 0;
    if (!vrijeme::parsirajVrijeme(polja[7], ucitanoVrijeme))
    {
        throw std::invalid_argument("Neispravan format vremena kreiranja zahtjeva.");
    }

    return ZahtjevPersonalnog(
        ucitaniId,
        ucitaniClanId,
        polja[2],
        ucitaniTerminId,
        ucitaniPredlozeniId,
        polja[5],
        polja[6],
        ucitanoVrijeme
    );
}
