#pragma once
#include <ctime>
#include <filesystem>

class ZamrzavanjeClanarine {
  public:
    static void prikazi(const std::filesystem::path& putanjaClanovi = "data/clanovi.txt", const std::filesystem::path& putanjaClanarine = "data/clanarine.txt");
    static void azuriraj(std::time_t sada, const std::filesystem::path& putanja = "data/clanarine.txt");
    static bool zamrzni(int clanarinaId, std::time_t pocetak, int brojDana, const std::filesystem::path& putanja = "data/clanarine.txt");
};