#pragma once
#include "Posjeta.h"
#include <filesystem>
#include <vector>
#include <string>
#include <ctime>
<<<<<<< HEAD
=======

>>>>>>> ec19ebd (#12 Provjera clanarine na ulazu)

class UpravljanjePosjetama {
  public:
    static std::vector<Posjeta> ucitajPosjete(const std::filesystem::path& putanja = "data/posjete.txt");
    static int brojPrisutnih(const std::filesystem::path& putanja = "data/posjete.txt");
<<<<<<< HEAD
    static std::string obradiKarticu(const std::string& brojKartice, int maxKapacitet, const std::filesystem::path& putanjaPosjete = "data/posjete.txt", const std::filesystem::path& putanjaClanovi = "data/clanovi.txt");
    static void zatvoriNezatvorenePosjete(std::time_t sada, const std::filesystem::path& putanja = "data/posjete.txt");
=======
    static std::string obradiKarticu(const std::string& brojKartice, int maxKapacitet, const std::filesystem::path& putanjaPosjete = "data/posjete.txt", const std::filesystem::path& putanjaClanovi = "data/clanovi.txt", const std::filesystem::path& putanjaClanarine = "data/clanarine.txt");
    static bool imaPersonalniTreningDanas(int clanId, std::time_t sada);
>>>>>>> ec19ebd (#12 Provjera clanarine na ulazu)
};