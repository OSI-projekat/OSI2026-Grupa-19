#pragma once

#include "Clanarina.h"
#include "Clan.h"
#include "Uplata.h"

#include <filesystem>
#include <string>

class Racun
{
public:
    static bool generisi(
        const Uplata& uplata,
        const Clan& clan,
        const Clanarina& clanarina,
        const std::string& format,
        std::filesystem::path& izgenerisanaPutanja);
};
