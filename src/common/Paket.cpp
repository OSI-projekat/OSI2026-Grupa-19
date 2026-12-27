#include "Paket.h"
#include "FormatPodatka.h"

#include <cmath>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace
{
    int procitajCijeliBroj(const std::string& tekst)
    {
        std::size_t procitano = 0;
        int broj = std::stoi(tekst, &procitano);
        if (procitano != tekst.size())
        {
            throw std::invalid_argument("Neispravan broj u fajlu sa paketima: " + tekst);
        }
        return broj;
    }

    double procitajDecimalniBroj(const std::string& tekst)
    {
        std::size_t procitano = 0;
        double broj = std::stod(tekst, &procitano);
        if (procitano != tekst.size())
        {
            throw std::invalid_argument("Neispravan broj u fajlu sa paketima: " + tekst);
        }
        return broj;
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
        throw std::invalid_argument("Neispravna vrijednost u fajlu sa paketima: " + tekst);
    }
}

Paket::Paket(int idPaketa, const std::string& noviNaziv, double novaCijena, const std::string& noviTip, int novaKolicina, int noviSatOd, int noviSatDo, bool imaGrupne,bool jeAktivanPaket) : id(idPaketa), cijena(0), kolicina(0), satOd(0), satDo(24), grupniTreninzi(imaGrupne), aktivan(jeAktivanPaket)
{
    if (idPaketa <= 0)
    {
        throw std::invalid_argument("ID paketa mora biti pozitivan broj.");
    }

    this->setNaziv(noviNaziv);
    this->setCijena(novaCijena);
    this->setTip(noviTip);
    this->setKolicina(novaKolicina);
    this->setDobaDana(noviSatOd, noviSatDo);
}

int Paket::getId() const { return this->id; }
const std::string& Paket::getNaziv() const { return this->naziv; }
double Paket::getCijena() const { return this->cijena; }
const std::string& Paket::getTip() const { return this->tip; }
int Paket::getKolicina() const { return this->kolicina; }
int Paket::getSatOd() const { return this->satOd; }
int Paket::getSatDo() const { return this->satDo; }
bool Paket::imaGrupneTreninge() const { return this->grupniTreninzi; }
bool Paket::jeAktivan() const { return this->aktivan; }

void Paket::setNaziv(const std::string& noviNaziv)
{
    if (noviNaziv.empty())
    {
        throw std::invalid_argument("Naziv paketa ne smije biti prazan.");
    }
    this->naziv = noviNaziv;
}

void Paket::setCijena(double novaCijena)
{
    double zaokruzena = std::round(novaCijena * 100) / 100;
    if (!(zaokruzena > 0))
    {
        throw std::invalid_argument("Cijena mora biti veća od 0.");
    }
    this->cijena = zaokruzena;
}

void Paket::setTip(const std::string& noviTip)
{
    if (noviTip != "trajanje" && noviTip != "dolasci" && noviTip != "personalni")
    {
        throw std::invalid_argument("Neispravan tip paketa: " + noviTip);
    }
    this->tip = noviTip;
}

void Paket::setKolicina(int novaKolicina)
{
    if (novaKolicina <= 0)
    {
        throw std::invalid_argument("Trajanje ili broj dolazaka mora biti veći od 0.");
    }
    this->kolicina = novaKolicina;
}

void Paket::setDobaDana(int noviSatOd, int noviSatDo)
{
    if (noviSatOd < 0 || noviSatDo > 24 || noviSatOd >= noviSatDo)
    {
        throw std::invalid_argument("Neispravan raspon sati.");
    }
    this->satOd = noviSatOd;
    this->satDo = noviSatDo;
}

void Paket::setGrupniTreninzi(bool imaGrupne) { this->grupniTreninzi = imaGrupne; }
void Paket::setAktivan(bool jeAktivanPaket) { this->aktivan = jeAktivanPaket; }

std::string Paket::uRed() const
{
    std::ostringstream cijenaTekst;
    cijenaTekst << std::fixed << std::setprecision(2) << this->cijena;

    return FormatPodatka::spojiRed({
        std::to_string(this->id),
        this->naziv,
        cijenaTekst.str(),
        this->tip,
        std::to_string(this->kolicina),
        std::to_string(this->satOd),
        std::to_string(this->satDo),
        this->grupniTreninzi ? "da" : "ne",
        this->aktivan ? "aktivan" : "neaktivan"
    });
}

Paket Paket::izReda(const std::string& linija)
{
    std::vector<std::string> polja = FormatPodatka::razdvojiRed(linija);
    if (polja.size() != 9)
    {
        throw std::invalid_argument("Neispravan format reda za paket.");
    }
    if (polja[8] != "aktivan" && polja[8] != "neaktivan")
    {
        throw std::invalid_argument("Neispravan status paketa: " + polja[8]);
    }

    return Paket(procitajCijeliBroj(polja[0]), polja[1],procitajDecimalniBroj(polja[2]), polja[3], procitajCijeliBroj(polja[4]), procitajCijeliBroj(polja[5]), procitajCijeliBroj(polja[6]), procitajDaNe(polja[7]), polja[8] == "aktivan");
}