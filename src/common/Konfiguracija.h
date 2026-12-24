#pragma once

#include <string>

class Konfiguracija
{
private:
    int maxKapacitet;
    int rokPotvrdeMinuti;

public:
    Konfiguracija();

    bool ucitaj(const std::string &putanja = "data/config.txt");

    int getMaxKapacitet() const;
    int getRokPotvrdeMinuti() const;

    void setMaxKapacitet(int noviMaxKapacitet);
    void setRokPotvrdeMinuti(int noviRokPotvrdeMinuti);
};
