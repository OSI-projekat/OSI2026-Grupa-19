#pragma once

#include <ctime>
#include <string>

class ListaCekanja
{
private:
    int treningId;
    int clanId;
    std::time_t vrijemeDodavanja;
    std::string status;
    std::time_t rokPotvrde;

public:
    ListaCekanja();
    ListaCekanja(int treningId,
                 int clanId,
                 std::time_t vrijemeDodavanja,
                 const std::string& status = "ceka",
                 std::time_t rokPotvrde = 0);

    int getTreningId() const;
    int getClanId() const;
    std::time_t getVrijemeDodavanja() const;
    const std::string& getStatus() const;
    std::time_t getRokPotvrde() const;

    void setTreningId(int noviTreningId);
    void setClanId(int noviClanId);
    void setVrijemeDodavanja(std::time_t novoVrijemeDodavanja);
    void setStatus(const std::string& noviStatus);
    void setRokPotvrde(std::time_t noviRokPotvrde);

    std::string uRed() const;
    static ListaCekanja izReda(const std::string& linija);
};
