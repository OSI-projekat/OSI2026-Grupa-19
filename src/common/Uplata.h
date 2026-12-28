#pragma once

#include <ctime>
#include <string>

class Uplata
{
private:
    int id;
    int clanarinaId;
    int clanId;
    double iznos;
    std::time_t vrijeme;
    std::string opis;

public:
    Uplata();
    Uplata(int id,
           int clanarinaId,
           int clanId,
           double iznos,
           std::time_t vrijeme,
           const std::string& opis);

    int getId() const;
    int getClanarinaId() const;
    int getClanId() const;
    double getIznos() const;
    std::time_t getVrijeme() const;
    const std::string& getOpis() const;

    std::string uRed() const;
    static Uplata izReda(const std::string& linija);
};
