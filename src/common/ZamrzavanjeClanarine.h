#pragma once
#include <ctime>
#include <filesystem>

class ZamrzavanjeClanarine {
  public:
    static void azuriraj(std::time_t sada, const std::filesystem::path& putanja = "data/clanarine.txt");
};