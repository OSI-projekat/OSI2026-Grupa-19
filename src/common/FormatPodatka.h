#pragma once

#include <string>
#include <vector>

std::string kodirajPolje(const std::string& ulaz);
std::string dekodirajPolje(const std::string& ulaz);
std::string spojiRed(const std::vector<std::string>& polja);
std::vector<std::string> razdvojiRed(const std::string& linija);