#pragma once
#include <ctime>
#include <filesystem>
#include <string>

class UpravljanjeClanarinama {
  public:
    static std::string iskoristiUlazak(int clanId, std::time_t sada, const std::filesystem::path& putanja = "data/clanarine.txt");
    static std::string opisStatusa(int clanId, std::time_t sada, const std::filesystem::path& putanja = "data/clanarine.txt");
    static void osvjeziClanarine(std::time_t sada, const std::filesystem::path& putanja = "data/clanarine.txt");
};