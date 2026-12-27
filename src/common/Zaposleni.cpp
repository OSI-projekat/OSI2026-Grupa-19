#include "Zaposleni.h"
#include "FormatPodatka.h"

#include <stdexcept>
#include <vector>

Zaposleni::Zaposleni()
    : korisnickoIme(""),
      ime(""),
      prezime(""),
      specijalizacija("")
{
}

Zaposleni::Zaposleni(const std::string& korisnickoIme,
                     const std::string& ime,
                     const std::string& prezime,
                     const std::string& specijalizacija)
    : korisnickoIme(korisnickoIme),
      ime(ime),
      prezime(prezime),
      specijalizacija(specijalizacija)
{
}

const std::string& Zaposleni::getKorisnickoIme() const
{
    return this->korisnickoIme;
}

const std::string& Zaposleni::getIme() const
{
    return this->ime;
}

const std::string& Zaposleni::getPrezime() const
{
    return this->prezime;
}

const std::string& Zaposleni::getSpecijalizacija() const
{
    return this->specijalizacija;
}

void Zaposleni::setKorisnickoIme(const std::string& korisnickoIme)
{
    this->korisnickoIme = korisnickoIme;
}

void Zaposleni::setIme(const std::string& ime)
{
    this->ime = ime;
}

void Zaposleni::setPrezime(const std::string& prezime)
{
    this->prezime = prezime;
}

void Zaposleni::setSpecijalizacija(const std::string& specijalizacija)
{
    this->specijalizacija = specijalizacija;
}

std::string Zaposleni::uRed() const
{
    return FormatPodatka::spojiRed({
        this->korisnickoIme,
        this->ime,
        this->prezime,
        this->specijalizacija
    });
}

Zaposleni Zaposleni::izReda(const std::string& linija)
{
    std::vector<std::string> polja = FormatPodatka::razdvojiRed(linija);
    if (polja.size() != 4)
    {
        throw std::invalid_argument("Neispravan format reda za zaposlenog.");
    }

    return Zaposleni(polja[0], polja[1], polja[2], polja[3]);
}
