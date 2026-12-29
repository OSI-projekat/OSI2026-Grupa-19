#pragma once

#include <ctime>
#include <string>

class Prisustvo
{
private:
    int id;
    int treningId;
    int clanId;
    std::string status;
    std::time_t vrijemeEvidentiranja;

public:
    Prisustvo();
    Prisustvo(int id,
              int treningId,
              int clanId,
              const std::string& status,
              std::time_t vrijemeEvidentiranja);

    int getId() const;
    int getTreningId() const;
    int getClanId() const;
    const std::string& getStatus() const;
    std::time_t getVrijemeEvidentiranja() const;

    void setId(int noviId);
    void setTreningId(int noviTreningId);
    void setClanId(int noviClanId);
    void setStatus(const std::string& noviStatus);
    void setVrijemeEvidentiranja(std::time_t novoVrijemeEvidentiranja);

    std::string uRed() const;
    static Prisustvo izReda(const std::string& linija);
};
