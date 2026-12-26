#pragma once

#include <string>
#include <vector>

class FormatPodatka
{
public:
    static std::string kodirajPolje(const std::string& ulaz);
    static std::string dekodirajPolje(const std::string& ulaz);
    static std::string spojiRed(const std::vector<std::string>& polja);
    static std::vector<std::string> razdvojiRed(const std::string& linija);
};