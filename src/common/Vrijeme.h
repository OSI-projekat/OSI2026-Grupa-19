#pragma once
#include <ctime>
#include <string>


namespace vrijeme {
  std::time_t trenutnoVrijeme();
  std::string formatirajVrijeme(std::time_t vrijeme);
  bool parsirajVrijeme(const std::string &str, std::time_t &rezultat);
  std::string formatirajDatum(std::time_t vrijeme);
  bool parsirajDatum(const std::string &str, std::time_t &rezultat);
  long long razlikaUMinutama(std::time_t od, std::time_t doVremena);
  long long razlikaUSatima(std::time_t od, std::time_t doVremena);
  long razlikaUDanima(std::time_t od, std::time_t doVremena);
  std::time_t dodajDane(std::time_t vrijeme, int brojDana);
  int satUDanu(std::time_t vrijeme);
  bool istiDan(std::time_t a, std::time_t b);
}
