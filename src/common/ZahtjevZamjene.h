#pragma once

#include <ctime>
#include <string>

class ZahtjevZamjene
{
private:
    int id;
    int treningId;
    std::string originalniTrenerId;
    std::string noviTrenerId;
    std::string razlog;
    std::string status;
    std::time_t vrijemeKreiranja;

public:
    static constexpr const char* PODRAZUMIJEVANA_PUTANJA = "data/zahtjevi_zamjene.txt";

    ZahtjevZamjene(int idZahtjeva,
                   int noviTreningId,
                   const std::string& noviOriginalniTrenerId,
                   std::time_t novoVrijemeKreiranja,
                   const std::string& noviRazlog = "",
                   const std::string& noviStatus = "otvoren",
                   const std::string& noviZamjenskiTrenerId = "");

    int getId() const;
    int getTreningId() const;
    const std::string& getOriginalniTrenerId() const;
    const std::string& getNoviTrenerId() const;
    const std::string& getRazlog() const;
    const std::string& getStatus() const;
    std::time_t getVrijemeKreiranja() const;

    void setTreningId(int noviTreningId);
    void setOriginalniTrenerId(const std::string& noviOriginalniTrenerId);
    void setNoviTrenerId(const std::string& noviZamjenskiTrenerId);
    void setRazlog(const std::string& noviRazlog);
    void setStatus(const std::string& noviStatus);
    void setVrijemeKreiranja(std::time_t novoVrijemeKreiranja);

    std::string uRed() const;
    static ZahtjevZamjene izReda(const std::string& linija);
};
