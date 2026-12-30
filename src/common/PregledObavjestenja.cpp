#include "PregledObavjestenja.h"
#include "Dogadjaji.h"
#include "Obavjestenje.h"
#include "OtkazivanjeTreninga.h"
#include "SkladisteFajlova.h"
#include "Unos.h"
#include "Vrijeme.h"
#include <algorithm>
#include <iostream>
#include <vector>

namespace {
  const std::string PUTANJA = "data/obavjestenja.txt";

  bool jeNovije(const Obavjestenje& prvo, const Obavjestenje& drugo) {
    return prvo.getVrijeme() > drugo.getVrijeme();
  }

  // samo obavjestenja ovog korisnika, od najnovijeg ka najstarijem
  std::vector<Obavjestenje> ucitajObavjestenja(const std::string& korisnikId, const std::string& uloga) {
    std::vector<Obavjestenje> obavjestenja;
    for (const std::string& red : SkladisteFajlova::procitajRedove(PUTANJA)) {
      Obavjestenje obavjestenje = Obavjestenje::izReda(red);
      if (obavjestenje.getKorisnikId() == korisnikId && obavjestenje.getUloga() == uloga) obavjestenja.push_back(obavjestenje);
    }

    // u fajlu su novija na kraju, pa prvo okrenemo redoslijed
    std::reverse(obavjestenja.begin(), obavjestenja.end());
    std::stable_sort(obavjestenja.begin(), obavjestenja.end(), jeNovije);
    return obavjestenja;
  }

  void ukloni(const Obavjestenje& obavjestenje) {
    SkladisteFajlova::izmijeniRedove(PUTANJA, [&](std::vector<std::string>& redovi) {
      auto mjesto = std::find(redovi.begin(), redovi.end(), obavjestenje.uRed());
      if (mjesto != redovi.end()) redovi.erase(mjesto);
    });
  }

  // obavjestenje o otkazanom treningu nudi i izbor drugog termina
  bool nudiDrugiTermin(const Obavjestenje& obavjestenje) {
    return obavjestenje.getUloga() == "clan" && obavjestenje.getPoruka().find("opcija Otkazani treninzi") != std::string::npos;
  }
}

void PregledObavjestenja::prikazi(const std::string& korisnikId, const std::string& uloga) {
  while (true) {
    std::vector<Obavjestenje> obavjestenja = ucitajObavjestenja(korisnikId, uloga);
    if (obavjestenja.empty()) {
      std::cout << "Nemate obavještenja.\n";
      unos::pauziraj();
      unos::ocistiEkran();
      return;
    }

    std::vector<std::string> opcije;
    for (const Obavjestenje& obavjestenje : obavjestenja) {
      opcije.push_back(vrijeme::formatirajVrijeme(obavjestenje.getVrijeme()) + " - " + obavjestenje.getPoruka());
    }
    int izbor = unos::prikaziMeni("Obavještenja", opcije, "Povratak");
    if (izbor == 0) return;

    dogadjaji::obradiVremenskeDogadjaje();
    Obavjestenje izabrano = obavjestenja[izbor - 1];
    std::vector<std::string> radnje = {"Ukloni obavještenje"};
    if (nudiDrugiTermin(izabrano)) radnje.push_back("Izaberi drugi termin");

    izbor = unos::prikaziMeni(izabrano.getPoruka(), radnje, "Povratak");
    if (izbor == 1) ukloni(izabrano);
    if (izbor == 2) {
      OtkazivanjeTreninga::prikaziOtkazane(std::stoi(korisnikId));
      unos::pauziraj();
      unos::ocistiEkran();
    }
  }
}