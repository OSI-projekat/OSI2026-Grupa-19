#include "GrupniTrening.h"
#include "FormatPodatka.h"
#include "Vrijeme.h"

#include <cstddef>
#include <limits>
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
            throw std::invalid_argument("Neispravan broj u fajlu grupnih treninga: " + tekst);
        }
        return broj;
    }

    unsigned int procitajPozitivanBroj(const std::string& tekst)
    {
        if (tekst.empty() || tekst[0] == '-')
        {
            throw std::invalid_argument("Neispravan broj u fajlu grupnih treninga: " + tekst);
        }

        std::size_t procitano = 0;
        unsigned long vrijednost = std::stoul(tekst, &procitano);
        if (procitano != tekst.size() || vrijednost > std::numeric_limits<unsigned int>::max())
        {
            throw std::invalid_argument("Neispravan broj u fajlu grupnih treninga: " + tekst);
        }
        return static_cast<unsigned int>(vrijednost);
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
        throw std::invalid_argument("Neispravna logička vrijednost u fajlu grupnih treninga: " + tekst);
    }
}

GrupniTrening::GrupniTrening(int idTreninga,
                             const std::string& noviTipTreninga,
                             const std::string& novoKorisnickoImeTrenera,
                             std::time_t noviDatumIVrijemePocetka,
                             unsigned int novoTrajanjeMinuti,
                             unsigned int noviMinUcesnika,
                             unsigned int noviMaxUcesnika,
                             const std::string& noviStatus,
                             bool jeProvjera3hIzvrsena)
    : id(idTreninga),
      datumIVrijemePocetka(0),
      trajanjeMinuti(0),
      minUcesnika(0),
      maxUcesnika(0),
      provjera3hIzvrsena(jeProvjera3hIzvrsena)
{
    if (idTreninga <= 0)
    {
        throw std::invalid_argument("ID grupnog treninga mora biti pozitivan broj.");
    }

    this->setTipTreninga(noviTipTreninga);
    this->setKorisnickoImeTrenera(novoKorisnickoImeTrenera);
    this->setDatumIVrijemePocetka(noviDatumIVrijemePocetka);
    this->setTrajanjeMinuti(novoTrajanjeMinuti);
    this->setBrojUcesnika(noviMinUcesnika, noviMaxUcesnika);
    this->setStatus(noviStatus);
}

int GrupniTrening::getId() const
{
    return this->id;
}

const std::string& GrupniTrening::getTipTreninga() const
{
    return this->tipTreninga;
}

const std::string& GrupniTrening::getKorisnickoImeTrenera() const
{
    return this->korisnickoImeTrenera;
}

std::time_t GrupniTrening::getDatumIVrijemePocetka() const
{
    return this->datumIVrijemePocetka;
}

unsigned int GrupniTrening::getTrajanjeMinuti() const
{
    return this->trajanjeMinuti;
}

unsigned int GrupniTrening::getMinUcesnika() const
{
    return this->minUcesnika;
}

unsigned int GrupniTrening::getMaxUcesnika() const
{
    return this->maxUcesnika;
}

const std::string& GrupniTrening::getStatus() const
{
    return this->status;
}

bool GrupniTrening::jeProvjera3hIzvrsena() const
{
    return this->provjera3hIzvrsena;
}

void GrupniTrening::setTipTreninga(const std::string& noviTipTreninga)
{
    if (noviTipTreninga.empty())
    {
        throw std::invalid_argument("Tip treninga ne smije biti prazan.");
    }
    this->tipTreninga = noviTipTreninga;
}

void GrupniTrening::setKorisnickoImeTrenera(const std::string& novoKorisnickoImeTrenera)
{
    if (novoKorisnickoImeTrenera.empty())
    {
        throw std::invalid_argument("Korisničko ime trenera ne smije biti prazno.");
    }
    this->korisnickoImeTrenera = novoKorisnickoImeTrenera;
}

void GrupniTrening::setDatumIVrijemePocetka(std::time_t noviDatumIVrijemePocetka)
{
    if (noviDatumIVrijemePocetka <= 0)
    {
        throw std::invalid_argument("Datum i vrijeme početka treninga nisu ispravni.");
    }
    this->datumIVrijemePocetka = noviDatumIVrijemePocetka;
}

void GrupniTrening::setTrajanjeMinuti(unsigned int novoTrajanjeMinuti)
{
    if (novoTrajanjeMinuti == 0)
    {
        throw std::invalid_argument("Trajanje treninga mora biti veće od 0.");
    }
    this->trajanjeMinuti = novoTrajanjeMinuti;
}

void GrupniTrening::setBrojUcesnika(unsigned int noviMinUcesnika, unsigned int noviMaxUcesnika)
{
    if (noviMinUcesnika == 0 || noviMaxUcesnika == 0)
    {
        throw std::invalid_argument("Minimalan i maksimalan broj učesnika moraju biti veći od 0.");
    }
    if (noviMinUcesnika > noviMaxUcesnika)
    {
        throw std::invalid_argument("Minimalan broj učesnika ne može biti veći od maksimalnog.");
    }
    this->minUcesnika = noviMinUcesnika;
    this->maxUcesnika = noviMaxUcesnika;
}

void GrupniTrening::setStatus(const std::string& noviStatus)
{
    if (noviStatus != "zakazan" && noviStatus != "otkazan" && noviStatus != "odrzan")
    {
        throw std::invalid_argument("Neispravan status grupnog treninga: " + noviStatus);
    }
    this->status = noviStatus;
}

void GrupniTrening::setProvjera3hIzvrsena(bool jeProvjera3hIzvrsena)
{
    this->provjera3hIzvrsena = jeProvjera3hIzvrsena;
}

std::string GrupniTrening::uRed() const
{
    return FormatPodatka::spojiRed({
        std::to_string(this->id),
        this->tipTreninga,
        this->korisnickoImeTrenera,
        vrijeme::formatirajVrijeme(this->datumIVrijemePocetka),
        std::to_string(this->trajanjeMinuti),
        std::to_string(this->minUcesnika),
        std::to_string(this->maxUcesnika),
        this->status,
        this->provjera3hIzvrsena ? "true" : "false"
    });
}

GrupniTrening GrupniTrening::izReda(const std::string& linija)
{
    std::vector<std::string> polja = FormatPodatka::razdvojiRed(linija);
    if (polja.size() != 9)
    {
        throw std::invalid_argument("Neispravan format reda za grupni trening.");
    }

    std::time_t pocetak = 0;
    if (!vrijeme::parsirajVrijeme(polja[3], pocetak))
    {
        throw std::invalid_argument("Neispravan format datuma i vremena početka: " + polja[3]);
    }

    return GrupniTrening(procitajCijeliBroj(polja[0]),
                         polja[1],
                         polja[2],
                         pocetak,
                         procitajPozitivanBroj(polja[4]),
                         procitajPozitivanBroj(polja[5]),
                         procitajPozitivanBroj(polja[6]),
                         polja[7],
                         procitajBool(polja[8]));
}
