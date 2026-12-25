#include "Unos.h"
#include <iostream>
#include <stdexcept>
#include <algorithm>
#include "Vrijeme.h"

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

namespace unos {
  void podesiKonzolu() {
    #ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    #endif
  }

  static std::string ukloniRazmake(const std::string &tekst) {
    std::size_t pocetak = tekst.find_first_not_of(" \t\r");
    if(pocetak == std::string::npos) return "";
    std::size_t kraj = tekst.find_last_not_of(" \t\r");
    return tekst.substr(pocetak, kraj - pocetak + 1);
  }

  static std::string procitajLiniju(const std::string &poruka) {
    std::cout << poruka;
    std::string linija;
    if(!std::getline(std::cin, linija)) throw std::runtime_error("Unos je prekinut.");
    return ukloniRazmake(linija);
  }
  int unesiCijeliBroj(const std::string &poruka, int najmanji, int najveci) {
  while(true){
    std::string linija = procitajLiniju(poruka);
    std::size_t procitano = 0;
    try {
      int broj = std::stoi(linija, &procitano);
      if(procitano != linija.size() || broj < najmanji || broj > najveci) {
        std::cout << "Greška: unesite broj od " << najmanji << " do " << najveci << std::endl;
        continue;
      }
      else 
      return broj;
    }
    catch(const std::invalid_argument &) {
      std::cout << "Greška: unesite cijeli broj.\n";
    }

    catch(const std::out_of_range &) {
      std::cout << "Greška: broj je izvan opsega.\n";
     }
    }
  }

  std::string unesiOpcioniTekst(const std::string &poruka) {
    return procitajLiniju(poruka);
  }

  std::string unesiTekst(const std::string &poruka) {
    while(true){
      std::string linija = procitajLiniju(poruka);
      if(linija.empty()) std::cout <<"Greška: polje ne smije biti prazno.\n";
      else return linija;
    }
  }

  double unesiDecimalniBroj(const std::string &poruka, double najmanji, double najveci) {
    while(true){
    std::string linija = procitajLiniju(poruka);
    std::replace(linija.begin(), linija.end(), ',', '.');
    if(linija.find_first_not_of("0123456789.") != std::string::npos) {
      std::cout << "Greška: unesite broj, npr. 49,50.\n";
      continue;
    }
    std::size_t procitano = 0;
    try {
      double broj = std::stod(linija, &procitano);
      if(procitano != linija.size() || broj < najmanji || broj > najveci) {
        std::cout << "Greška: unesite broj od " << najmanji << " do " << najveci << std::endl;
        continue;
      }
      else 
      return broj;
    }
    catch(const std::invalid_argument &) {
      std::cout << "Greška: unesite broj, npr. 49,50.\n";
    }

    catch(const std::out_of_range &) {
      std::cout << "Greška: broj je izvan opsega.\n";
     }
    }
  }

  std::time_t unesiDatum(const std::string &poruka) {
    while(true) {
      std::string linija = procitajLiniju(poruka);
      std::time_t rezultat = 0;
      if(vrijeme::parsirajDatum(linija, rezultat)) return rezultat;
      else std::cout << "Greška: datum nije ispravan. Primjer: 25.12.2026.\n";
    }
  }
  
  std::time_t unesiDatumIVrijeme(const std::string &poruka) {
    while(true){
      std::string linija = procitajLiniju(poruka);
      std::time_t rezultat = 0;
      if(vrijeme::parsirajVrijeme(linija, rezultat)) return rezultat;
      else std::cout << "Greška: datum nije ispravan. Primjer: 25.12.2026. 18:00\n";
    }
  }

  int prikaziMeni(const std::string &naslov, const std::vector<std::string> &opcije, const std::string &nultaOpcija) {
    std::cout << "\n=== " << naslov << " ===\n";
    for(std::size_t i = 0; i < opcije.size(); i++){
      std::cout << i + 1 << " - " << opcije[i] << std::endl;
    }
    std::cout << "0 - " << nultaOpcija << std::endl;
    return unesiCijeliBroj("Izbor: ", 0, static_cast<int>(opcije.size()));
  }
}

