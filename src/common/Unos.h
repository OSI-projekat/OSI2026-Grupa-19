#pragma once
#include <string>
#include <ctime>
#include <vector>

namespace unos {
  void podesiKonzolu();
  void ocistiEkran();
  void pauziraj();
  int unesiCijeliBroj(const std::string &poruka, int najmanji, int najveci);
  std::string unesiOpcioniTekst(const std::string &poruka);
  std::string unesiTekst(const std::string &poruka);
  std::string unesiLozinku(const std::string &poruka);
  double unesiDecimalniBroj(const std::string &poruka, double najmanji, double najveci);
  std::time_t unesiDatum(const std::string &poruka);
  std::time_t unesiDatumIVrijeme(const std::string &poruka);
  int prikaziMeni(const std::string &naslov, const std::vector<std::string> &opcije, const std::string &nultaOpcija);
}