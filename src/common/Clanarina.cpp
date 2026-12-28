#include "Clanarina.h"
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
            throw std::invalid_argument("Neispravan cijeli broj u fajlu članarina.");
        }
        return vrijednost;
    }

    double procitajCijenu(const std::string& tekst)
    {
        std::size_t procitano = 0;
        double vrijednost = std::stod(tekst, &procitano);
        if (procitano != tekst.size() || !(vrijednost > 0))
        {
            throw std::invalid_argument("Neispravna cijena u fajlu članarina.");
        }
        return vrijednost;
    }

    bool procitajDaNe(const std::string& tekst)
    {
        if (tekst == "da")
        {
            return true;
        }
        if (tekst == "ne")
        {
            return false;
        }
        throw std::invalid_argument("Neispravna logicka vrijednost u fajlu članarina.");
    }

    std::string formatirajDatum(std::time_t datum)
    {
        return datum == 0 ? "" : vrijeme::formatirajDatum(datum);
    }

    std::time_t procitajDatum(const std::string& tekst)
    {
        if (tekst.empty())
        {
            return 0;
        }
        std::time_t datum = 0;
        if (!vrijeme::parsirajDatum(tekst, datum))
        {
            throw std::invalid_argument("Neispravan datum u fajlu članarina.");
        }
        return datum;
    }
}

Clanarina::Clanarina()
    : id(0),
      clanId(0),
      paketId(0),
      cijena(0),
      kolicina(0),
      satOd(0),
      satDo(24),
      grupniTreninzi(false),
      datumPocetka(0),
      datumIsteka(0),
      preostaloDolasaka(0),
      preostaloTermina(0),
      status("neaktivan")
{
}

Clanarina::Clanarina(int id,
                     int clanId,
                     int paketId,
                     const std::string& nazivPaketa,
                     double cijena,
                     const std::string& tip,
                     int kolicina,
                     int satOd,
                     int satDo,
                     bool grupniTreninzi,
                     std::time_t datumPocetka,
                     std::time_t datumIsteka,
                     int preostaloDolasaka,
                     int preostaloTermina,
                     const std::string& korisnickoImeTrenera,
                     const std::string& status)
    : id(id),
      clanId(clanId),
      paketId(paketId),
      nazivPaketa(nazivPaketa),
      cijena(cijena),
      tip(tip),
      kolicina(kolicina),
      satOd(satOd),
      satDo(satDo),
      grupniTreninzi(grupniTreninzi),
      datumPocetka(datumPocetka),
      datumIsteka(datumIsteka),
      preostaloDolasaka(preostaloDolasaka),
      preostaloTermina(preostaloTermina),
      korisnickoImeTrenera(korisnickoImeTrenera),
      status(status)
{
    if (this->id <= 0 || this->clanId <= 0 || this->paketId <= 0)
    {
        throw std::invalid_argument("Neispravni ID-jevi članarine.");
    }
    if (this->tip != "trajanje" && this->tip != "dolasci" && this->tip != "personalni")
    {
        throw std::invalid_argument("Neispravan tip članarine.");
    }
    if (this->nazivPaketa.empty() || !(this->cijena > 0))
    {
        throw std::invalid_argument("Neispravni podaci o paketu članarine.");
    }
    this->setStatus(status);
}

int Clanarina::getId() const { return this->id; }
int Clanarina::getClanId() const { return this->clanId; }
int Clanarina::getPaketId() const { return this->paketId; }
const std::string& Clanarina::getNazivPaketa() const { return this->nazivPaketa; }
double Clanarina::getCijena() const { return this->cijena; }
const std::string& Clanarina::getTip() const { return this->tip; }
int Clanarina::getKolicina() const { return this->kolicina; }
int Clanarina::getSatOd() const { return this->satOd; }
int Clanarina::getSatDo() const { return this->satDo; }
bool Clanarina::imaGrupneTreninge() const { return this->grupniTreninzi; }
std::time_t Clanarina::getDatumPocetka() const { return this->datumPocetka; }
std::time_t Clanarina::getDatumIsteka() const { return this->datumIsteka; }
int Clanarina::getPreostaloDolasaka() const { return this->preostaloDolasaka; }
int Clanarina::getPreostaloTermina() const { return this->preostaloTermina; }
const std::string& Clanarina::getKorisnickoImeTrenera() const { return this->korisnickoImeTrenera; }
const std::string& Clanarina::getStatus() const { return this->status; }
bool Clanarina::jeAktivna() const { return this->status == "aktivan"; }
bool Clanarina::jeZamrzavanjeIskoristeno() const { return this->pocetakZamrzavanja != 0; }
std::time_t Clanarina::getPocetakZamrzavanja() const {
    return this->pocetakZamrzavanja;
}
std::time_t Clanarina::getKrajZamrzavanja() const {
    return this->krajZamrzavanja;
}

void Clanarina::setDatumPocetka(std::time_t datumPocetka) { this->datumPocetka = datumPocetka; }
void Clanarina::setDatumIsteka(std::time_t datumIsteka) { this->datumIsteka = datumIsteka; }
void Clanarina::setPreostaloDolasaka(int preostaloDolasaka) { this->preostaloDolasaka = preostaloDolasaka; }
void Clanarina::setPreostaloTermina(int preostaloTermina) { this->preostaloTermina = preostaloTermina; }
void Clanarina::setKorisnickoImeTrenera(const std::string& korisnickoImeTrenera)
{
    this->korisnickoImeTrenera = korisnickoImeTrenera;
}
void Clanarina::setStatus(const std::string& status)
{
    if (status != "aktivan" && status != "ceka" && status != "neaktivan" && status != "zamrznuta")
    {
        throw std::invalid_argument("Neispravan status članarine.");
    }
    this->status = status;
}


void Clanarina::setZamrzavanje(std::time_t pocetak, std::time_t kraj)
{
    this->pocetakZamrzavanja = pocetak;
    this->krajZamrzavanja = kraj;
}

std::string Clanarina::uRed() const
{
    std::ostringstream cijenaTekst;
    cijenaTekst << std::fixed << std::setprecision(2) << this->cijena;

    return FormatPodatka::spojiRed({
        std::to_string(this->id),
        std::to_string(this->clanId),
        std::to_string(this->paketId),
        this->nazivPaketa,
        cijenaTekst.str(),
        this->tip,
        std::to_string(this->kolicina),
        std::to_string(this->satOd),
        std::to_string(this->satDo),
        this->grupniTreninzi ? "da" : "ne",
        formatirajDatum(this->datumPocetka),
        formatirajDatum(this->datumIsteka),
        std::to_string(this->preostaloDolasaka),
        std::to_string(this->preostaloTermina),
        this->korisnickoImeTrenera,
        this->status,
        formatirajDatum(this->pocetakZamrzavanja),
        formatirajDatum(this->krajZamrzavanja)
    });
}

Clanarina Clanarina::izReda(const std::string& linija)
{
    std::vector<std::string> polja = FormatPodatka::razdvojiRed(linija);
    if (polja.size() != 16 && polja.size() != 18)
    {
        throw std::invalid_argument("Neispravan format reda za članarinu.");
    }
    if (polja[15] != "aktivan" && polja[15] != "ceka" && polja[15] != "neaktivan" && polja[15] != "zamrznuta")
    {
        throw std::invalid_argument("Neispravan status članarine.");
    }

    Clanarina clanarina(
        procitajCijeliBroj(polja[0]),
        procitajCijeliBroj(polja[1]),
        procitajCijeliBroj(polja[2]),
        polja[3],
        procitajCijenu(polja[4]),
        polja[5],
        procitajCijeliBroj(polja[6]),
        procitajCijeliBroj(polja[7]),
        procitajCijeliBroj(polja[8]),
        procitajDaNe(polja[9]),
        procitajDatum(polja[10]),
        procitajDatum(polja[11]),
        procitajCijeliBroj(polja[12]),
        procitajCijeliBroj(polja[13]),
        polja[14],
        polja[15]);
        if (polja.size() == 18) clanarina.setZamrzavanje(procitajDatum(polja[16]), procitajDatum(polja[17]));
    return clanarina;
}
