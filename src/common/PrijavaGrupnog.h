#pragma once

#include <ctime>
#include <string>

class PrijavaGrupnog
{
private:
    int id;
    int treningId;
    int clanId;
    std::time_t vrijemePrijave;
    std::string status;

public:
    PrijavaGrupnog();
    PrijavaGrupnog(int id,
                   int treningId,
                   int clanId,
                   std::time_t vrijemePrijave,
                   const std::string& status = "prijavljen");

    int getId() const;
    int getTreningId() const;
    int getClanId() const;
    std::time_t getVrijemePrijave() const;
    const std::string& getStatus() const;

    void setId(int noviId);
    void setTreningId(int noviTreningId);
    void setClanId(int noviClanId);
    void setVrijemePrijave(std::time_t novoVrijemePrijave);
    void setStatus(const std::string& noviStatus);

    std::string uRed() const;
    static PrijavaGrupnog izReda(const std::string& linija);
};
