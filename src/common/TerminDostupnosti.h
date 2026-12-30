#pragma once

#include <ctime>
#include <string>

class TerminDostupnosti
{
private:
    int id;
    std::string trenerId;
    std::time_t datum;
    std::time_t vrijemePocetka;
    std::time_t vrijemeKraja;
    std::string status;

public:
    TerminDostupnosti();
    TerminDostupnosti(int id,
                      const std::string& trenerId,
                      std::time_t datum,
                      std::time_t vrijemePocetka,
                      std::time_t vrijemeKraja,
                      const std::string& status = "slobodan");

    int getId() const;
    const std::string& getTrenerId() const;
    std::time_t getDatum() const;
    std::time_t getVrijemePocetka() const;
    std::time_t getVrijemeKraja() const;
    const std::string& getStatus() const;

    void setId(int noviId);
    void setTrenerId(const std::string& noviTrenerId);
    void setVrijemeTermina(std::time_t noviDatum,
                           std::time_t novoVrijemePocetka,
                           std::time_t novoVrijemeKraja);
    void setStatus(const std::string& noviStatus);

    std::string uRed() const;
    static TerminDostupnosti izReda(const std::string& linija);
};
