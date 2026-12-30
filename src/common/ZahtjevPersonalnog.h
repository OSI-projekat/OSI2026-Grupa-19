#pragma once

#include <ctime>
#include <string>

class ZahtjevPersonalnog
{
private:
    int id;
    int clanId;
    std::string trenerId;
    int terminId;
    int predlozeniTerminId;
    std::string status;
    std::string porukaTrenera;
    std::time_t vrijemeKreiranja;

public:
    ZahtjevPersonalnog();
    ZahtjevPersonalnog(int id,
                       int clanId,
                       const std::string& trenerId,
                       int terminId,
                       int predlozeniTerminId,
                       const std::string& status,
                       const std::string& porukaTrenera,
                       std::time_t vrijemeKreiranja);

    int getId() const;
    int getClanId() const;
    const std::string& getTrenerId() const;
    int getTerminId() const;
    int getPredlozeniTerminId() const;
    const std::string& getStatus() const;
    const std::string& getPorukaTrenera() const;
    std::time_t getVrijemeKreiranja() const;

    void setId(int noviId);
    void setClanId(int noviClanId);
    void setTrenerId(const std::string& noviTrenerId);
    void setTerminId(int noviTerminId);
    void setPredlozeniTerminId(int noviPredlozeniTerminId);
    void setStatus(const std::string& noviStatus);
    void setPorukaTrenera(const std::string& novaPorukaTrenera);
    void setVrijemeKreiranja(std::time_t novoVrijemeKreiranja);

    std::string uRed() const;
    static ZahtjevPersonalnog izReda(const std::string& linija);
};
