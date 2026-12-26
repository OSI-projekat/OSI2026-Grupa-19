#pragma once

#include <cstddef>
#include <ctime>
#include <string>

class KorisnickiNalog
{
private:
    std::string korisnicko_ime;
    std::string hes_lozinke;
    std::string uloga;
    std::string status_aktivnosti;
    std::size_t br_neuspjesnih_pokusaja;
    std::time_t vrijeme_zakljucavanja;

public:
    KorisnickiNalog();
    KorisnickiNalog(const std::string& korisnickoIme,
                    const std::string& hesLozinke,
                    const std::string& uloga,
                    const std::string& statusAktivnosti = "aktivan",
                    std::size_t brNeuspjesnihPokusaja = 0,
                    std::time_t vrijemeZakljucavanja = 0);

    const std::string& getKorisnickoIme() const;
    const std::string& getHesLozinke() const;
    const std::string& getUloga() const;
    const std::string& getStatusAktivnosti() const;
    std::size_t getBrNeuspjesnihPokusaja() const;
    std::time_t getVrijemeZakljucavanja() const;

    void setKorisnickoIme(const std::string& korisnickoIme);
    void setHesLozinke(const std::string& hesLozinke);
    void setUloga(const std::string& uloga);
    void setStatusAktivnosti(const std::string& statusAktivnosti);
    void setBrNeuspjesnihPokusaja(std::size_t brNeuspjesnihPokusaja);
    void setVrijemeZakljucavanja(std::time_t vrijemeZakljucavanja);

    std::string uRed() const;
    static KorisnickiNalog izReda(const std::string& linija);
};
