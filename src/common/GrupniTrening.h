#pragma once

#include <ctime>
#include <string>

class GrupniTrening
{
private:
    int id;
    std::string tipTreninga;
    std::string korisnickoImeTrenera;
    std::time_t datumIVrijemePocetka;
    unsigned int trajanjeMinuti;
    unsigned int minUcesnika;
    unsigned int maxUcesnika;
    std::string status;
    bool provjera3hIzvrsena;

public:
    GrupniTrening(int idTreninga,
                  const std::string& noviTipTreninga,
                  const std::string& novoKorisnickoImeTrenera,
                  std::time_t noviDatumIVrijemePocetka,
                  unsigned int novoTrajanjeMinuti,
                  unsigned int noviMinUcesnika,
                  unsigned int noviMaxUcesnika,
                  const std::string& noviStatus = "zakazan",
                  bool jeProvjera3hIzvrsena = false);

    int getId() const;
    const std::string& getTipTreninga() const;
    const std::string& getKorisnickoImeTrenera() const;
    std::time_t getDatumIVrijemePocetka() const;
    unsigned int getTrajanjeMinuti() const;
    unsigned int getMinUcesnika() const;
    unsigned int getMaxUcesnika() const;
    const std::string& getStatus() const;
    bool jeProvjera3hIzvrsena() const;

    void setTipTreninga(const std::string& noviTipTreninga);
    void setKorisnickoImeTrenera(const std::string& novoKorisnickoImeTrenera);
    void setDatumIVrijemePocetka(std::time_t noviDatumIVrijemePocetka);
    void setTrajanjeMinuti(unsigned int novoTrajanjeMinuti);
    void setBrojUcesnika(unsigned int noviMinUcesnika, unsigned int noviMaxUcesnika);
    void setStatus(const std::string& noviStatus);
    void setProvjera3hIzvrsena(bool jeProvjera3hIzvrsena);

    std::string uRed() const;
    static GrupniTrening izReda(const std::string& linija);
};
