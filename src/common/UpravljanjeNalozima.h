#pragma once

#include "KorisnickiNalog.h"

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

class UpravljanjeNalozima
{
public:
    static std::vector<KorisnickiNalog> ucitajNaloge(
        const std::filesystem::path& putanja = "data/nalozi.txt");

    static void provjeriInicijalnogAdmina(
        const std::filesystem::path& putanja = "data/nalozi.txt");

    static std::optional<KorisnickiNalog> prijaviSe(
        const std::string& tipPrograma,
        const std::filesystem::path& putanja = "data/nalozi.txt");
};
