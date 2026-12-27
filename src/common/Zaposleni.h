#pragma once

#include <string>

class Zaposleni
{
private:
    std::string korisnickoIme;
    std::string ime;
    std::string prezime;
    std::string specijalizacija;

public:
    Zaposleni();
    Zaposleni(const std::string& korisnickoIme,
              const std::string& ime,
              const std::string& prezime,
              const std::string& specijalizacija = "");

    const std::string& getKorisnickoIme() const;
    const std::string& getIme() const;
    const std::string& getPrezime() const;
    const std::string& getSpecijalizacija() const;

    void setKorisnickoIme(const std::string& korisnickoIme);
    void setIme(const std::string& ime);
    void setPrezime(const std::string& prezime);
    void setSpecijalizacija(const std::string& specijalizacija);

    std::string uRed() const;
    static Zaposleni izReda(const std::string& linija);
};
