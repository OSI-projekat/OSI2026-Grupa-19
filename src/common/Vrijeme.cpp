#include "Vrijeme.h"
#include <iomanip>
#include <sstream>
#include <cmath>
#include <stdexcept>

namespace vrijeme {
  static std::tm uLokalnoVrijeme(std::time_t t) {
  std::tm *lokalno = std::localtime(&t);
  if (lokalno == nullptr) throw std::runtime_error("Neispravno vrijeme.");
  return *lokalno;
}

std::time_t trenutnoVrijeme() {
  return std::time(nullptr);
}

std::string formatirajVrijeme(std::time_t vrijeme) {
  std::tm lokalno = uLokalnoVrijeme(vrijeme);
  std::ostringstream tok;
  tok << std::put_time(&lokalno, "%d.%m.%Y. %H:%M");
  return tok.str();
}

bool parsirajVrijeme(const std::string &str, std::time_t &rezultat) {
  std::istringstream tok(str);
  int dan, mjesec, godina, sati, minuti;
  char znak1, znak2, znak3, znak4;
  tok >> dan >> znak1 >> mjesec >> znak2 >> godina >> znak3 >> sati >> znak4 >> minuti;
  if(!tok) return false;
  if (znak1 != '.' || znak2 != '.' || znak3 != '.' || znak4 != ':') return false;
  char visak;
  if(tok >> visak) return false;
  if (godina < 2000 || godina > 2100) return false;
  std::tm lokalno = {};
  lokalno.tm_mday = dan;
  lokalno.tm_mon = mjesec - 1;
  lokalno.tm_year = godina - 1900;
  lokalno.tm_isdst = -1;
  lokalno.tm_hour = sati;
  lokalno.tm_min = minuti;
  std::time_t lokalnoVrijeme = std::mktime(&lokalno);
  if (lokalnoVrijeme == -1) return false;
  if(lokalno.tm_mday != dan || lokalno.tm_mon != mjesec - 1 || lokalno.tm_year != godina - 1900 || lokalno.tm_hour != sati || lokalno.tm_min != minuti) return false;
  else rezultat = lokalnoVrijeme;
  return true;
}

std::string formatirajDatum(std::time_t vrijeme) {
  std::tm lokalno = uLokalnoVrijeme(vrijeme);
  std::ostringstream tok;
  tok << std::put_time(&lokalno, "%d.%m.%Y.");
  return tok.str();
}

bool parsirajDatum(const std::string &str, std::time_t &rezultat) {
  return parsirajVrijeme(str + " 00:00", rezultat);
}

long long razlikaUMinutama(std::time_t od, std::time_t doVremena) {
  return (doVremena - od) / 60;
}

long long razlikaUSatima(std::time_t od, std::time_t doVremena) {
  return razlikaUMinutama(od, doVremena) / 60;
}

int satUDanu(std::time_t vrijeme) {
  return uLokalnoVrijeme(vrijeme).tm_hour;
}

bool istiDan(std::time_t a, std::time_t b) {
  std::tm aVrijeme = uLokalnoVrijeme(a);
  std::tm bVrijeme = uLokalnoVrijeme(b);
  return (aVrijeme.tm_mday == bVrijeme.tm_mday && aVrijeme.tm_mon == bVrijeme.tm_mon && aVrijeme.tm_year == bVrijeme.tm_year);
}

std::time_t dodajDane(std::time_t vrijeme, int brojDana) {
  std::tm lokalno = uLokalnoVrijeme(vrijeme);
  lokalno.tm_mday += brojDana;
  lokalno.tm_isdst = -1;
  return std::mktime(&lokalno);
}

long razlikaUDanima(std::time_t od, std::time_t doVremena) {
  std::tm vrijemeOd = uLokalnoVrijeme(od);
  std::tm vrijemeDo= uLokalnoVrijeme(doVremena);

  vrijemeOd.tm_hour = 12;
  vrijemeOd.tm_min = 0;
  vrijemeOd.tm_sec = 0;
  vrijemeOd.tm_isdst = -1;

  vrijemeDo.tm_hour = 12;
  vrijemeDo.tm_min = 0;
  vrijemeDo.tm_sec = 0;
  vrijemeDo.tm_isdst = -1;
  
  std::time_t prvo = std::mktime(&vrijemeOd);
  std::time_t drugo = std::mktime(&vrijemeDo); 


  return std::lround((drugo - prvo)/86400.0);
  }
}
