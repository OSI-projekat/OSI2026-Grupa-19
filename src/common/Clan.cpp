#include "Clan.h"
#include "FormatPodatka.h"
#include "Vrijeme.h"

#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace
{
    bool jeValidanStatus(const std::string& statusAktivnosti)
    {
        return statusAktivnosti == "aktivan" ||
               statusAktivnosti == "neaktivan";
    }

    bool jeValidanStatusZabrane(const std::string& statusZabrane)
    {
        return statusZabrane == "nema" ||
               statusZabrane == "aktivna";
    }

    bool parsirajDatumIliVrijeme(const std::string& tekst, std::time_t& rezultat)
    {
        return vrijeme::parsirajVrijeme(tekst, rezultat) ||
               vrijeme::parsirajDatum(tekst, rezultat);
    }

    std::string spojiDatumeNedolazaka(const std::vector<std::time_t>& datumi)
    {
        std::string rezultat;
        for (std::size_t i = 0; i < datumi.size(); ++i)
        {
            if (i > 0)
            {
                rezultat += ",";
            }
            rezultat += vrijeme::formatirajVrijeme(datumi[i]);
        }
        return rezultat;
    }

    std::vector<std::time_t> razdvojiDatumeNedolazaka(const std::string& tekst)
    {
        std::vector<std::time_t> datumi;
        if (tekst.empty())
        {
            return datumi;
        }

        std::istringstream tok(tekst);
        std::string stavka;
        while (std::getline(tok, stavka, ','))
        {
            std::time_t datum = 0;
            if (!parsirajDatumIliVrijeme(stavka, datum))
            {
                throw std::invalid_argument("Neispravan format datuma nedolaska člana.");
            }
            datumi.push_back(datum);
        }
        return datumi;
    }

    int parsirajId(const std::string& tekst)
    {
        if (tekst.empty() || tekst[0] == '-')
        {
            throw std::invalid_argument("Neispravan ID člana.");
        }

        std::size_t pozicija = 0;
        int vrijednost = std::stoi(tekst, &pozicija);
        if (pozicija != tekst.size() || vrijednost <= 0)
        {
            throw std::invalid_argument("Neispravan ID člana.");
        }
        return vrijednost;
    }

    std::size_t parsirajBrojPokusaja(const std::string& tekst)
    {
        if (tekst.empty() || tekst[0] == '-')
        {
            throw std::invalid_argument("Neispravan broj neuspješnih pokušaja člana.");
        }

        std::size_t pozicija = 0;
        unsigned long long vrijednost = std::stoull(tekst, &pozicija);
        if (pozicija != tekst.size())
        {
            throw std::invalid_argument("Neispravan broj neuspješnih pokušaja člana.");
        }
        return static_cast<std::size_t>(vrijednost);
    }

    std::string formatirajVrijemeSaSekundama(std::time_t vrijeme)
    {
        std::tm* lokalno = std::localtime(&vrijeme);
        if (lokalno == nullptr)
        {
            throw std::runtime_error("Neispravno vrijeme zaključavanja člana.");
        }
        std::ostringstream tok;
        tok << std::put_time(lokalno, "%d.%m.%Y. %H:%M:%S");
        return tok.str();
    }

    bool parsirajVrijemeSaSekundama(const std::string& str, std::time_t& rezultat)
    {
        std::istringstream tok(str);
        int dan = 0;
        int mjesec = 0;
        int godina = 0;
        int sati = 0;
        int minuti = 0;
        int sekunde = 0;
        char t1 = '\0';
        char t2 = '\0';
        char t3 = '\0';
        char d1 = '\0';
        char d2 = '\0';

        tok >> dan >> t1 >> mjesec >> t2 >> godina >> t3 >> sati >> d1 >> minuti >> d2 >> sekunde;
        if (!tok || t1 != '.' || t2 != '.' || t3 != '.' || d1 != ':' || d2 != ':')
        {
            return false;
        }

        char visak = '\0';
        if (tok >> visak)
        {
            return false;
        }

        if (godina < 2000 || godina > 2100)
        {
            return false;
        }

        std::tm lokalno = {};
        lokalno.tm_mday = dan;
        lokalno.tm_mon = mjesec - 1;
        lokalno.tm_year = godina - 1900;
        lokalno.tm_hour = sati;
        lokalno.tm_min = minuti;
        lokalno.tm_sec = sekunde;
        lokalno.tm_isdst = -1;

        std::time_t lokalnoVrijeme = std::mktime(&lokalno);
        if (lokalnoVrijeme == -1)
        {
            return false;
        }

        if (lokalno.tm_mday != dan ||
            lokalno.tm_mon != mjesec - 1 ||
            lokalno.tm_year != godina - 1900 ||
            lokalno.tm_hour != sati ||
            lokalno.tm_min != minuti ||
            lokalno.tm_sec != sekunde)
        {
            return false;
        }

        rezultat = lokalnoVrijeme;
        return true;
    }
}

Clan::Clan()
    : id(0),
      ime(""),
      prezime(""),
      kontakt(""),
      korisnickoIme(""),
      hesLozinke(""),
      brojKartice(""),
      statusAktivnosti("aktivan"),
      brNeuspjesnihPokusaja(0),
      vrijemeZakljucavanja(0),
      datumiNedolazaka(),
      statusZabrane("nema"),
      datumIstekaZabrane(0)
{
}

Clan::Clan(int id,
           const std::string& ime,
           const std::string& prezime,
           const std::string& kontakt,
           const std::string& korisnickoIme,
           const std::string& hesLozinke,
           const std::string& brojKartice,
           const std::string& statusAktivnosti,
           std::size_t brNeuspjesnihPokusaja,
           std::time_t vrijemeZakljucavanja,
           const std::vector<std::time_t>& datumiNedolazaka,
           const std::string& statusZabrane,
           std::time_t datumIstekaZabrane)
    : id(0),
      ime(ime),
      prezime(prezime),
      kontakt(kontakt),
      korisnickoIme(korisnickoIme),
      hesLozinke(hesLozinke),
      brojKartice(brojKartice),
      statusAktivnosti("aktivan"),
      brNeuspjesnihPokusaja(brNeuspjesnihPokusaja),
      vrijemeZakljucavanja(vrijemeZakljucavanja),
      datumiNedolazaka(datumiNedolazaka),
      statusZabrane("nema"),
      datumIstekaZabrane(0)
{
    this->setId(id);
    this->setStatusAktivnosti(statusAktivnosti);
    this->setStatusZabrane(statusZabrane);
    this->setDatumIstekaZabrane(datumIstekaZabrane);
}

int Clan::getId() const
{
    return this->id;
}

const std::string& Clan::getIme() const
{
    return this->ime;
}

const std::string& Clan::getPrezime() const
{
    return this->prezime;
}

const std::string& Clan::getKontakt() const
{
    return this->kontakt;
}

const std::string& Clan::getKorisnickoIme() const
{
    return this->korisnickoIme;
}

const std::string& Clan::getHesLozinke() const
{
    return this->hesLozinke;
}

const std::string& Clan::getBrojKartice() const
{
    return this->brojKartice;
}

const std::string& Clan::getStatusAktivnosti() const
{
    return this->statusAktivnosti;
}

std::size_t Clan::getBrNeuspjesnihPokusaja() const
{
    return this->brNeuspjesnihPokusaja;
}

std::time_t Clan::getVrijemeZakljucavanja() const
{
    return this->vrijemeZakljucavanja;
}

const std::vector<std::time_t>& Clan::getDatumiNedolazaka() const
{
    return this->datumiNedolazaka;
}

std::size_t Clan::getBrojPropustenihTreninga() const
{
    return this->datumiNedolazaka.size();
}

const std::string& Clan::getStatusZabrane() const
{
    return this->statusZabrane;
}

std::time_t Clan::getDatumIstekaZabrane() const
{
    return this->datumIstekaZabrane;
}

void Clan::setId(int noviId)
{
    if (noviId < 0)
    {
        throw std::invalid_argument("ID člana ne smije biti negativan.");
    }
    this->id = noviId;
}

void Clan::setIme(const std::string& novoIme)
{
    this->ime = novoIme;
}

void Clan::setPrezime(const std::string& novoPrezime)
{
    this->prezime = novoPrezime;
}

void Clan::setKontakt(const std::string& noviKontakt)
{
    this->kontakt = noviKontakt;
}

void Clan::setKorisnickoIme(const std::string& novoKorisnickoIme)
{
    this->korisnickoIme = novoKorisnickoIme;
}

void Clan::setHesLozinke(const std::string& noviHesLozinke)
{
    this->hesLozinke = noviHesLozinke;
}

void Clan::setBrojKartice(const std::string& noviBrojKartice)
{
    this->brojKartice = noviBrojKartice;
}

void Clan::setStatusAktivnosti(const std::string& noviStatus)
{
    if (!jeValidanStatus(noviStatus))
    {
        throw std::invalid_argument("Neispravan status aktivnosti člana: " + noviStatus);
    }
    this->statusAktivnosti = noviStatus;
}

void Clan::setBrNeuspjesnihPokusaja(std::size_t noviBroj)
{
    this->brNeuspjesnihPokusaja = noviBroj;
}

void Clan::setVrijemeZakljucavanja(std::time_t novoVrijeme)
{
    this->vrijemeZakljucavanja = novoVrijeme;
}

void Clan::setDatumiNedolazaka(const std::vector<std::time_t>& noviDatumiNedolazaka)
{
    this->datumiNedolazaka = noviDatumiNedolazaka;
}

void Clan::setStatusZabrane(const std::string& noviStatusZabrane)
{
    if (!jeValidanStatusZabrane(noviStatusZabrane))
    {
        throw std::invalid_argument("Neispravan status zabrane člana: " + noviStatusZabrane);
    }
    this->statusZabrane = noviStatusZabrane;
}

void Clan::setDatumIstekaZabrane(std::time_t noviDatumIstekaZabrane)
{
    if (noviDatumIstekaZabrane < 0)
    {
        throw std::invalid_argument("Datum isteka zabrane ne može biti negativan.");
    }
    this->datumIstekaZabrane = noviDatumIstekaZabrane;
}

std::string Clan::uRed() const
{
    std::string vrijemeStr = (this->vrijemeZakljucavanja == 0)
        ? ""
        : formatirajVrijemeSaSekundama(this->vrijemeZakljucavanja);
    std::string datumiNedolazakaStr = spojiDatumeNedolazaka(this->datumiNedolazaka);
    std::string istekZabraneStr = (this->datumIstekaZabrane == 0)
        ? ""
        : vrijeme::formatirajVrijeme(this->datumIstekaZabrane);

    return FormatPodatka::spojiRed({
        std::to_string(this->id),
        this->ime,
        this->prezime,
        this->kontakt,
        this->korisnickoIme,
        this->hesLozinke,
        this->brojKartice,
        this->statusAktivnosti,
        std::to_string(this->brNeuspjesnihPokusaja),
        vrijemeStr,
        datumiNedolazakaStr,
        this->statusZabrane,
        istekZabraneStr
    });
}

Clan Clan::izReda(const std::string& linija)
{
    std::vector<std::string> polja = FormatPodatka::razdvojiRed(linija);
    if (polja.size() != 10 && polja.size() != 13)
    {
        throw std::invalid_argument("Neispravan format reda za člana.");
    }

    int ucitaniId = parsirajId(polja[0]);
    std::size_t brPokusaja = parsirajBrojPokusaja(polja[8]);

    std::time_t vrijemeZakljucavanja = 0;
    if (!polja[9].empty())
    {
        if (!parsirajVrijemeSaSekundama(polja[9], vrijemeZakljucavanja))
        {
            throw std::invalid_argument("Neispravan format vremena zaključavanja člana.");
        }
    }

    std::vector<std::time_t> datumiNedolazaka;
    std::string statusZabrane = "nema";
    std::time_t datumIstekaZabrane = 0;

    if (polja.size() == 13)
    {
        datumiNedolazaka = razdvojiDatumeNedolazaka(polja[10]);
        if (!polja[11].empty())
        {
            statusZabrane = polja[11];
        }
        if (!polja[12].empty())
        {
            if (!parsirajDatumIliVrijeme(polja[12], datumIstekaZabrane))
            {
                throw std::invalid_argument("Neispravan format datuma isteka zabrane člana.");
            }
        }
    }

    return Clan(
        ucitaniId,
        polja[1],
        polja[2],
        polja[3],
        polja[4],
        polja[5],
        polja[6],
        polja[7],
        brPokusaja,
        vrijemeZakljucavanja,
        datumiNedolazaka,
        statusZabrane,
        datumIstekaZabrane
    );
}
