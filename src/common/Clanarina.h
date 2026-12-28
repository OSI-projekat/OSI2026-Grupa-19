#pragma once

#include <ctime>
#include <string>

class Clanarina
{
private:
    int id;
    int clanId;
    int paketId;
    std::string nazivPaketa;
    double cijena;
    std::string tip;
    int kolicina;
    int satOd;
    int satDo;
    bool grupniTreninzi;
    std::time_t datumPocetka;
    std::time_t datumIsteka;
    int preostaloDolasaka;
    int preostaloTermina;
    std::string korisnickoImeTrenera;
    std::string status;
    std::time_t pocetakZamrzavanja = 0;
    std::time_t krajZamrzavanja = 0;

public:
    Clanarina();
    Clanarina(int id,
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
              const std::string& status);

    int getId() const;
    int getClanId() const;
    int getPaketId() const;
    const std::string& getNazivPaketa() const;
    double getCijena() const;
    const std::string& getTip() const;
    int getKolicina() const;
    int getSatOd() const;
    int getSatDo() const;
    bool imaGrupneTreninge() const;
    std::time_t getDatumPocetka() const;
    std::time_t getDatumIsteka() const;
    int getPreostaloDolasaka() const;
    int getPreostaloTermina() const;
    const std::string& getKorisnickoImeTrenera() const;
    const std::string& getStatus() const;
    bool jeAktivna() const;
    bool jeZamrzavanjeIskoristeno() const;
    std::time_t getPocetakZamrzavanja() const;
    std::time_t getKrajZamrzavanja() const;
    void setDatumPocetka(std::time_t datumPocetka);
    void setDatumIsteka(std::time_t datumIsteka);
    void setPreostaloDolasaka(int preostaloDolasaka);
    void setPreostaloTermina(int preostaloTermina);
    void setKorisnickoImeTrenera(const std::string& korisnickoImeTrenera);
    void setStatus(const std::string& status);
    void setZamrzavanje(std::time_t pocetak, std::time_t kraj);
    std::string uRed() const;
    static Clanarina izReda(const std::string& linija);
};
