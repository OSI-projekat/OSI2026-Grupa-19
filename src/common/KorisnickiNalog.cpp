#include "KorisnickiNalog.h"
#include "FormatPodatka.h"

#include <iomanip>
#include <sstream>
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

    bool jeValidanStatusAktivnosti(const std::string& statusAktivnosti)
    {
        return statusAktivnosti == "aktivan" ||
               statusAktivnosti == "neaktivan";
    }

    std::string formatirajVrijemeSaSekundama(std::time_t vrijeme)
    {
        std::tm* lokalno = std::localtime(&vrijeme);
        if (lokalno == nullptr)
        {
            throw std::runtime_error("Neispravno vrijeme zaključavanja.");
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

KorisnickiNalog::KorisnickiNalog()
    : korisnicko_ime(""),
      hes_lozinke(""),
      uloga(""),
      status_aktivnosti("aktivan"),
      br_neuspjesnih_pokusaja(0),
      vrijeme_zakljucavanja(0)
{
}

KorisnickiNalog::KorisnickiNalog(const std::string& korisnickoIme,
                                 const std::string& hesLozinke,
                                 const std::string& uloga,
                                 const std::string& statusAktivnosti,
                                 std::size_t brNeuspjesnihPokusaja,
                                 std::time_t vrijemeZakljucavanja)
    : korisnicko_ime(korisnickoIme),
      hes_lozinke(hesLozinke),
      uloga(""),
      status_aktivnosti("aktivan"),
      br_neuspjesnih_pokusaja(brNeuspjesnihPokusaja),
      vrijeme_zakljucavanja(vrijemeZakljucavanja)
{
    this->setUloga(uloga);
    this->setStatusAktivnosti(statusAktivnosti);
}

const std::string& KorisnickiNalog::getKorisnickoIme() const
{
    return this->korisnicko_ime;
}

const std::string& KorisnickiNalog::getHesLozinke() const
{
    return this->hes_lozinke;
}

const std::string& KorisnickiNalog::getUloga() const
{
    return this->uloga;
}

const std::string& KorisnickiNalog::getStatusAktivnosti() const
{
    return this->status_aktivnosti;
}

std::size_t KorisnickiNalog::getBrNeuspjesnihPokusaja() const
{
    return this->br_neuspjesnih_pokusaja;
}

std::time_t KorisnickiNalog::getVrijemeZakljucavanja() const
{
    return this->vrijeme_zakljucavanja;
}

void KorisnickiNalog::setKorisnickoIme(const std::string& korisnickoIme)
{
    this->korisnicko_ime = korisnickoIme;
}

void KorisnickiNalog::setHesLozinke(const std::string& hesLozinke)
{
    this->hes_lozinke = hesLozinke;
}

void KorisnickiNalog::setUloga(const std::string& uloga)
{
    if (!jeValidnaUloga(uloga))
    {
        throw std::invalid_argument("Neispravna uloga korisničkog naloga: " + uloga);
    }

    this->uloga = uloga;
}

void KorisnickiNalog::setStatusAktivnosti(const std::string& statusAktivnosti)
{
    if (!jeValidanStatusAktivnosti(statusAktivnosti))
    {
        throw std::invalid_argument("Neispravan status aktivnosti: " + statusAktivnosti);
    }

    this->status_aktivnosti = statusAktivnosti;
}

void KorisnickiNalog::setBrNeuspjesnihPokusaja(std::size_t brNeuspjesnihPokusaja)
{
    this->br_neuspjesnih_pokusaja = brNeuspjesnihPokusaja;
}

void KorisnickiNalog::setVrijemeZakljucavanja(std::time_t vrijemeZakljucavanja)
{
    this->vrijeme_zakljucavanja = vrijemeZakljucavanja;
}

std::string KorisnickiNalog::uRed() const
{
    std::string vrijemeStr = (this->vrijeme_zakljucavanja == 0)
        ? ""
        : formatirajVrijemeSaSekundama(this->vrijeme_zakljucavanja);

    return FormatPodatka::spojiRed({
        this->korisnicko_ime,
        this->hes_lozinke,
        this->uloga,
        this->status_aktivnosti,
        std::to_string(this->br_neuspjesnih_pokusaja),
        vrijemeStr
    });
}

KorisnickiNalog KorisnickiNalog::izReda(const std::string& linija)
{
    std::vector<std::string> polja = FormatPodatka::razdvojiRed(linija);
    if (polja.size() != 6)
    {
        throw std::invalid_argument("Neispravan format reda za korisnički nalog.");
    }

    if (polja[4].empty() || polja[4][0] == '-')
    {
        throw std::invalid_argument("Neispravan broj neuspješnih pokušaja.");
    }

    std::size_t pozicija = 0;
    unsigned long long parsiraniBroj = std::stoull(polja[4], &pozicija);
    if (pozicija != polja[4].size())
    {
        throw std::invalid_argument("Neispravan broj neuspješnih pokušaja.");
    }
    std::size_t brPokusaja = static_cast<std::size_t>(parsiraniBroj);

    std::time_t vrijemeZakljucavanja = 0;
    if (!polja[5].empty())
    {
        if (!parsirajVrijemeSaSekundama(polja[5], vrijemeZakljucavanja))
        {
            throw std::invalid_argument("Neispravan format vremena zaključavanja.");
        }
    }

    return KorisnickiNalog(
        polja[0],
        polja[1],
        polja[2],
        polja[3],
        brPokusaja,
        vrijemeZakljucavanja
    );
}
