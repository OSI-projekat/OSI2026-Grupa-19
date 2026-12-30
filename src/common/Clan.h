#pragma once

#include <cstddef>
#include <ctime>
#include <string>
#include <vector>

class Clan
{
private:
    int id;
    std::string ime;
    std::string prezime;
    std::string kontakt;
    std::string korisnickoIme;
    std::string hesLozinke;
    std::string brojKartice;
    std::string statusAktivnosti;
    std::size_t brNeuspjesnihPokusaja;
    std::time_t vrijemeZakljucavanja;
    std::vector<std::time_t> datumiNedolazaka;
    std::string statusZabrane;
    std::time_t datumIstekaZabrane;

public:
    Clan();
    Clan(int id,
         const std::string& ime,
         const std::string& prezime,
         const std::string& kontakt,
         const std::string& korisnickoIme,
         const std::string& hesLozinke,
         const std::string& brojKartice,
         const std::string& statusAktivnosti = "aktivan",
         std::size_t brNeuspjesnihPokusaja = 0,
         std::time_t vrijemeZakljucavanja = 0,
         const std::vector<std::time_t>& datumiNedolazaka = {},
         const std::string& statusZabrane = "nema",
         std::time_t datumIstekaZabrane = 0);

    int getId() const;
    const std::string& getIme() const;
    const std::string& getPrezime() const;
    const std::string& getKontakt() const;
    const std::string& getKorisnickoIme() const;
    const std::string& getHesLozinke() const;
    const std::string& getBrojKartice() const;
    const std::string& getStatusAktivnosti() const;
    std::size_t getBrNeuspjesnihPokusaja() const;
    std::time_t getVrijemeZakljucavanja() const;
    const std::vector<std::time_t>& getDatumiNedolazaka() const;
    std::size_t getBrojPropustenihTreninga() const;
    const std::string& getStatusZabrane() const;
    std::time_t getDatumIstekaZabrane() const;

    void setId(int id);
    void setIme(const std::string& ime);
    void setPrezime(const std::string& prezime);
    void setKontakt(const std::string& kontakt);
    void setKorisnickoIme(const std::string& korisnickoIme);
    void setHesLozinke(const std::string& hesLozinke);
    void setBrojKartice(const std::string& brojKartice);
    void setStatusAktivnosti(const std::string& statusAktivnosti);
    void setBrNeuspjesnihPokusaja(std::size_t brNeuspjesnihPokusaja);
    void setVrijemeZakljucavanja(std::time_t vrijemeZakljucavanja);
    void setDatumiNedolazaka(const std::vector<std::time_t>& datumiNedolazaka);
    void setStatusZabrane(const std::string& statusZabrane);
    void setDatumIstekaZabrane(std::time_t datumIstekaZabrane);

    std::string uRed() const;
    static Clan izReda(const std::string& linija);
};
