#pragma once

#include <ctime>
#include <filesystem>
#include <string>

// Instanciranje obavjestenja sluzi kada korisnik zeli da uzme jedno obavjestenje i da nesto sa njim radi
// Inace, samo se koristi static metoda da se posalje obavjestenje u fajl
class Obavjestenje
{
private:
    std::string korisnikId;
    std::string uloga;
    std::string poruka;
    std::time_t vrijemeSlanja;
    bool procitano;

public:
    Obavjestenje(const std::string& noviKorisnikId,
                 const std::string& novaUloga,
                 const std::string& novaPoruka,
                 std::time_t novoVrijeme,
                 bool jeProcitano = false);

    const std::string& getKorisnikId() const;
    const std::string& getUloga() const;
    const std::string& getPoruka() const;
    std::time_t getVrijeme() const;
    bool jeProcitano() const;

    void setKorisnikId(const std::string& noviKorisnikId);
    void setUloga(const std::string& novaUloga);
    void setPoruka(const std::string& novaPoruka);
    void setVrijeme(std::time_t novoVrijeme);
    void setProcitano(bool jeProcitano);

    std::string uRed() const;
    static Obavjestenje izReda(const std::string& linija);

    // Dodaje obavjestenje u fajl
    static void posaljiObavjestenje(
        const std::string& korisnikId,
        const std::string& uloga,
        const std::string& poruka,
        std::time_t vrijeme,
        const std::filesystem::path& putanjaFajla = "data/obavjestenja.txt");
};
