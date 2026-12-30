#include "ZapisNapretka.h"
#include "FormatPodatka.h"
#include "Vrijeme.h"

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
        int vrijednost = std::stoi(tekst, &procitano);
        if (procitano != tekst.size())
        {
            throw std::invalid_argument("Neispravan cijeli broj u fajlu evidencije napretka.");
        }
        return vrijednost;
    }

    double procitajDecimalniBroj(const std::string& tekst)
    {
        std::size_t procitano = 0;
        double vrijednost = std::stod(tekst, &procitano);
        if (procitano != tekst.size() || !std::isfinite(vrijednost))
        {
            throw std::invalid_argument("Neispravan decimalni broj u fajlu evidencije napretka.");
        }
        return vrijednost;
    }

    std::string formatirajDecimalniBroj(double vrijednost)
    {
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(2) << vrijednost;
        return oss.str();
    }

    std::time_t procitajDatum(const std::string& tekst)
    {
        std::time_t datum = 0;
        if (tekst.empty() || !vrijeme::parsirajDatum(tekst, datum))
        {
            throw std::invalid_argument("Neispravan datum u fajlu evidencije napretka.");
        }
        return datum;
    }

    void provjeriPozitivnuVrijednost(double vrijednost, const std::string& nazivPolja)
    {
        if (!std::isfinite(vrijednost) || !(vrijednost > 0.0))
        {
            throw std::invalid_argument(nazivPolja + " mora biti broj veći od 0.");
        }
    }
}

ZapisNapretka::ZapisNapretka()
    : id(0),
      clanId(0),
      trenerId(""),
      datum(0),
      tjelesnaMasa(0.0),
      procenatMasti(0.0),
      misicnaMasa(0.0),
      obimGrudi(0.0),
      obimStruka(0.0),
      obimKukova(0.0),
      planTreninga("")
{
}

ZapisNapretka::ZapisNapretka(int id,
                             int clanId,
                             const std::string& trenerId,
                             std::time_t datum,
                             double tjelesnaMasa,
                             double procenatMasti,
                             double misicnaMasa,
                             double obimGrudi,
                             double obimStruka,
                             double obimKukova,
                             const std::string& planTreninga)
    : id(0),
      clanId(0),
      trenerId(""),
      datum(0),
      tjelesnaMasa(0.0),
      procenatMasti(0.0),
      misicnaMasa(0.0),
      obimGrudi(0.0),
      obimStruka(0.0),
      obimKukova(0.0),
      planTreninga("")
{
    this->setId(id);
    this->setClanId(clanId);
    this->setTrenerId(trenerId);
    this->setDatum(datum);
    this->setTjelesnaMasa(tjelesnaMasa);
    this->setProcenatMasti(procenatMasti);
    this->setMisicnaMasa(misicnaMasa);
    this->setObimGrudi(obimGrudi);
    this->setObimStruka(obimStruka);
    this->setObimKukova(obimKukova);
    this->setPlanTreninga(planTreninga);
}

int ZapisNapretka::getId() const
{
    return this->id;
}

int ZapisNapretka::getClanId() const
{
    return this->clanId;
}

const std::string& ZapisNapretka::getTrenerId() const
{
    return this->trenerId;
}

std::time_t ZapisNapretka::getDatum() const
{
    return this->datum;
}

double ZapisNapretka::getTjelesnaMasa() const
{
    return this->tjelesnaMasa;
}

double ZapisNapretka::getProcenatMasti() const
{
    return this->procenatMasti;
}

double ZapisNapretka::getMisicnaMasa() const
{
    return this->misicnaMasa;
}

double ZapisNapretka::getObimGrudi() const
{
    return this->obimGrudi;
}

double ZapisNapretka::getObimStruka() const
{
    return this->obimStruka;
}

double ZapisNapretka::getObimKukova() const
{
    return this->obimKukova;
}

const std::string& ZapisNapretka::getPlanTreninga() const
{
    return this->planTreninga;
}

void ZapisNapretka::setId(int noviId)
{
    if (noviId <= 0)
    {
        throw std::invalid_argument("ID zapisa napretka mora biti pozitivan broj.");
    }
    this->id = noviId;
}

void ZapisNapretka::setClanId(int noviClanId)
{
    if (noviClanId <= 0)
    {
        throw std::invalid_argument("ID člana mora biti pozitivan broj.");
    }
    this->clanId = noviClanId;
}

void ZapisNapretka::setTrenerId(const std::string& noviTrenerId)
{
    if (noviTrenerId.empty())
    {
        throw std::invalid_argument("Korisničko ime trenera ne smije biti prazno.");
    }
    this->trenerId = noviTrenerId;
}

void ZapisNapretka::setDatum(std::time_t noviDatum)
{
    if (noviDatum <= 0)
    {
        throw std::invalid_argument("Datum zapisa napretka nije ispravan.");
    }
    this->datum = noviDatum;
}

void ZapisNapretka::setTjelesnaMasa(double novaTjelesnaMasa)
{
    provjeriPozitivnuVrijednost(novaTjelesnaMasa, "Tjelesna masa");
    this->tjelesnaMasa = novaTjelesnaMasa;
}

void ZapisNapretka::setProcenatMasti(double noviProcenatMasti)
{
    if (!std::isfinite(noviProcenatMasti) || noviProcenatMasti < 0.0 || noviProcenatMasti > 100.0)
    {
        throw std::invalid_argument("Procenat masti mora biti u opsegu [0, 100].");
    }
    this->procenatMasti = noviProcenatMasti;
}

void ZapisNapretka::setMisicnaMasa(double novaMisicnaMasa)
{
    provjeriPozitivnuVrijednost(novaMisicnaMasa, "Mišićna masa");
    this->misicnaMasa = novaMisicnaMasa;
}

void ZapisNapretka::setObimGrudi(double noviObimGrudi)
{
    provjeriPozitivnuVrijednost(noviObimGrudi, "Obim grudi");
    this->obimGrudi = noviObimGrudi;
}

void ZapisNapretka::setObimStruka(double noviObimStruka)
{
    provjeriPozitivnuVrijednost(noviObimStruka, "Obim struka");
    this->obimStruka = noviObimStruka;
}

void ZapisNapretka::setObimKukova(double noviObimKukova)
{
    provjeriPozitivnuVrijednost(noviObimKukova, "Obim kukova");
    this->obimKukova = noviObimKukova;
}

void ZapisNapretka::setPlanTreninga(const std::string& noviPlanTreninga)
{
    if (noviPlanTreninga.empty())
    {
        throw std::invalid_argument("Plan treninga ne smije biti prazan.");
    }
    this->planTreninga = noviPlanTreninga;
}

std::string ZapisNapretka::uRed() const
{
    return FormatPodatka::spojiRed({
        std::to_string(this->id),
        std::to_string(this->clanId),
        this->trenerId,
        vrijeme::formatirajDatum(this->datum),
        formatirajDecimalniBroj(this->tjelesnaMasa),
        formatirajDecimalniBroj(this->procenatMasti),
        formatirajDecimalniBroj(this->misicnaMasa),
        formatirajDecimalniBroj(this->obimGrudi),
        formatirajDecimalniBroj(this->obimStruka),
        formatirajDecimalniBroj(this->obimKukova),
        this->planTreninga
    });
}

ZapisNapretka ZapisNapretka::izReda(const std::string& linija)
{
    std::vector<std::string> polja = FormatPodatka::razdvojiRed(linija);
    if (polja.size() != 11)
    {
        throw std::invalid_argument("Neispravan format reda za zapis napretka.");
    }

    return ZapisNapretka(
        procitajCijeliBroj(polja[0]),
        procitajCijeliBroj(polja[1]),
        polja[2],
        procitajDatum(polja[3]),
        procitajDecimalniBroj(polja[4]),
        procitajDecimalniBroj(polja[5]),
        procitajDecimalniBroj(polja[6]),
        procitajDecimalniBroj(polja[7]),
        procitajDecimalniBroj(polja[8]),
        procitajDecimalniBroj(polja[9]),
        polja[10]);
}
