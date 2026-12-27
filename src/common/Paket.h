#pragma once

#include <string>

class Paket
{
private:
    int id;
    std::string naziv;
    double cijena;
    std::string tip;        
    int kolicina;
    int satOd;
    int satDo;
    bool grupniTreninzi;
    bool aktivan;

public:
    Paket(int idPaketa,
          const std::string& noviNaziv,
          double novaCijena,
          const std::string& noviTip,
          int novaKolicina,
          int noviSatOd,
          int noviSatDo,
          bool imaGrupne,
          bool jeAktivanPaket = true);

    int getId() const;
    const std::string& getNaziv() const;
    double getCijena() const;
    const std::string& getTip() const;
    int getKolicina() const;
    int getSatOd() const;
    int getSatDo() const;
    bool imaGrupneTreninge() const;
    bool jeAktivan() const;

    void setNaziv(const std::string& noviNaziv);
    void setCijena(double novaCijena);
    void setTip(const std::string& noviTip);
    void setKolicina(int novaKolicina);
    void setDobaDana(int noviSatOd, int noviSatDo);
    void setGrupniTreninzi(bool imaGrupne);
    void setAktivan(bool jeAktivanPaket);

    std::string uRed() const;
    static Paket izReda(const std::string& linija);
};