#include "Obavjestenje.h"
#include "FormatPodatka.h"
#include "SkladisteFajlova.h"
#include "Vrijeme.h"

#include <stdexcept>
#include <vector>

namespace
{
    bool jeValidnaUloga(const std::string& uloga)
    {
        return uloga == "clan" ||
               uloga == "trener" ||
               uloga == "recepcija" ||
               uloga == "uprava";
    }

    bool procitajBool(const std::string& tekst)
    {
        if (tekst == "true")
        {
            return true;
        }
        if (tekst == "false")
        {
            return false;
        }
        throw std::invalid_argument("Neispravna logička vrijednost u fajlu obavještenja: " + tekst);
    }
}

Obavjestenje::Obavjestenje(const std::string& noviKorisnikId,
                           const std::string& novaUloga,
                           const std::string& novaPoruka,
                           std::time_t novoVrijeme,
                           bool jeProcitano)
    : vrijemeSlanja(0),
      procitano(jeProcitano)
{
    this->setKorisnikId(noviKorisnikId);
    this->setUloga(novaUloga);
    this->setPoruka(novaPoruka);
    this->setVrijeme(novoVrijeme);
}

const std::string& Obavjestenje::getKorisnikId() const
{
    return this->korisnikId;
}

const std::string& Obavjestenje::getUloga() const
{
    return this->uloga;
}

const std::string& Obavjestenje::getPoruka() const
{
    return this->poruka;
}

std::time_t Obavjestenje::getVrijeme() const
{
    return this->vrijemeSlanja;
}

bool Obavjestenje::jeProcitano() const
{
    return this->procitano;
}

void Obavjestenje::setKorisnikId(const std::string& noviKorisnikId)
{
    if (noviKorisnikId.empty())
    {
        throw std::invalid_argument("ID korisnika za obavještenje ne smije biti prazan.");
    }
    this->korisnikId = noviKorisnikId;
}

void Obavjestenje::setUloga(const std::string& novaUloga)
{
    if (!jeValidnaUloga(novaUloga))
    {
        throw std::invalid_argument("Neispravna uloga za obavještenje: " + novaUloga);
    }
    this->uloga = novaUloga;
}

void Obavjestenje::setPoruka(const std::string& novaPoruka)
{
    if (novaPoruka.empty())
    {
        throw std::invalid_argument("Poruka obavještenja ne smije biti prazna.");
    }
    this->poruka = novaPoruka;
}

void Obavjestenje::setVrijeme(std::time_t novoVrijeme)
{
    if (novoVrijeme <= 0)
    {
        throw std::invalid_argument("Vrijeme obavještenja nije ispravno.");
    }
    this->vrijemeSlanja = novoVrijeme;
}

void Obavjestenje::setProcitano(bool jeProcitano)
{
    this->procitano = jeProcitano;
}

std::string Obavjestenje::uRed() const
{
    return FormatPodatka::spojiRed({
        this->korisnikId,
        this->uloga,
        this->poruka,
        vrijeme::formatirajVrijeme(this->vrijemeSlanja),
        this->procitano ? "true" : "false"
    });
}

Obavjestenje Obavjestenje::izReda(const std::string& linija)
{
    std::vector<std::string> polja = FormatPodatka::razdvojiRed(linija);
    if (polja.size() != 5)
    {
        throw std::invalid_argument("Neispravan format reda za obavještenje.");
    }

    std::time_t vrijemeSlanja = 0;
    if (!vrijeme::parsirajVrijeme(polja[3], vrijemeSlanja))
    {
        throw std::invalid_argument("Neispravan format vremena obavještenja: " + polja[3]);
    }

    return Obavjestenje(polja[0],
                        polja[1],
                        polja[2],
                        vrijemeSlanja,
                        procitajBool(polja[4]));
}

void Obavjestenje::posaljiObavjestenje(const std::string& korisnikId,
                                       const std::string& uloga,
                                       const std::string& poruka,
                                       std::time_t vrijeme,
                                       const std::filesystem::path& putanjaFajla)
{
    Obavjestenje novoObavjestenje(korisnikId, uloga, poruka, vrijeme, false);
    SkladisteFajlova::izmijeniRedove(putanjaFajla, [&novoObavjestenje](std::vector<std::string>& redovi)
    {
        redovi.push_back(novoObavjestenje.uRed());
    });
}
