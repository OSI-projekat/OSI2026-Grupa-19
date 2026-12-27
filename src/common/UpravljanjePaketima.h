#pragma once
#include "Paket.h"
#include <filesystem>
#include <vector>

class UpravljanjePaketima
{
public:
    static std::vector<Paket> ucitajPakete(
        const std::filesystem::path& putanja = "data/paketi.txt");

    // Samo paketi koji se nude za nove uplate
    static std::vector<Paket> ucitajAktivnePakete(
        const std::filesystem::path& putanja = "data/paketi.txt");

    static void prikaziMeni(
        const std::filesystem::path& putanja = "data/paketi.txt");
};