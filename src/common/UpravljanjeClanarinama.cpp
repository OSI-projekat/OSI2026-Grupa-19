#include "UpravljanjeClanarinama.h"
#include "Clanarina.h"
#include "SkladisteFajlova.h"
#include "Vrijeme.h"
#include <vector>
#include <map>

namespace {
  bool jeZavrsena(const Clanarina& clanarina, std::time_t sada) {
    if(clanarina.getTip() == "trajanje") return clanarina.getDatumIsteka() <= sada;
    else return clanarina.getPreostaloDolasaka() <= 0;
  }

  void aktiviraj(Clanarina& clanarina, std::time_t pocetak) {
    clanarina.setStatus("aktivan");
    clanarina.setDatumPocetka(pocetak);
    if (clanarina.getTip() == "trajanje") {
      clanarina.setDatumIsteka(vrijeme::dodajDane(pocetak, clanarina.getKolicina()));
    }
  }

  bool osvjeziRedove(std::vector<std::string>& redovi, std::time_t sada) {
    std::time_t danas = 0;
    vrijeme::parsirajDatum(vrijeme::formatirajDatum(sada), danas);

    std::map<int, Clanarina> prethodne;
    bool promijenjeno = false;

    for(std::string& red : redovi) {
      Clanarina clanarina = Clanarina::izReda(red);
      if(clanarina.getTip() == "personalni") continue;

      auto prethodna = prethodne.find(clanarina.getClanId());
      bool imaPrethodnu = prethodna != prethodne.end();

      if(clanarina.getStatus() == "ceka" && (!imaPrethodnu || prethodna->second.getStatus() == "neaktivan")) {
        std::time_t pocetak = danas;
        if (imaPrethodnu && prethodna->second.getTip() == "trajanje") {
          pocetak = prethodna->second.getDatumIsteka();
        }
        aktiviraj(clanarina, pocetak);
        promijenjeno = true;
      }

      if(clanarina.getStatus() == "aktivan" && jeZavrsena(clanarina, sada)){
        clanarina.setStatus("neaktivan");
        promijenjeno = true;
      }

      red = clanarina.uRed();
      prethodne[clanarina.getClanId()] = clanarina;
    }
    return promijenjeno;
  }
}

std::string UpravljanjeClanarinama::iskoristiUlazak(int clanId, std::time_t sada, const std::filesystem::path& putanja) {
  std::string razlog = "nemate aktivnu članarinu.";
  int sat = vrijeme::satUDanu(sada);

  SkladisteFajlova::izmijeniRedove(putanja, [&](std::vector<std::string>& redovi) {
    for (std::string& red : redovi) {
      Clanarina clanarina = Clanarina::izReda(red);

      // preskoci tudje, one koje cekaju i personalne pakete
      if (clanarina.getClanId() != clanId || clanarina.getStatus() == "ceka" || clanarina.getTip() == "personalni") continue;
      if (clanarina.getStatus() == "zamrznuta") {
        razlog = "članarina je zamrznuta, ponovo važi od " + vrijeme::formatirajDatum(clanarina.getKrajZamrzavanja());
      }
      else if (clanarina.getTip() == "trajanje" && clanarina.getDatumIsteka() <= sada) {
        razlog = "članarina je istekla " + vrijeme::formatirajDatum(clanarina.getDatumIsteka());
      }
      else if (clanarina.getTip() == "dolasci" && clanarina.getPreostaloDolasaka() <= 0) {
        razlog = "iskoristili ste sve dolaske.";
      }
      else if (clanarina.getStatus() != "aktivan") {
        continue;
      }
      else if(clanarina.getDatumPocetka() > sada) {
        razlog = "članarina počinje " + vrijeme::formatirajDatum(clanarina.getDatumPocetka());
      }
      else if(sat < clanarina.getSatOd() || sat >= clanarina.getSatDo()) {
        razlog = "vaš paket važi od " + std::to_string(clanarina.getSatOd()) + " do " + std::to_string(clanarina.getSatDo()) + " h.";
      }
      else {
        // sve je u redu, moze uci
        if (clanarina.getTip() == "dolasci") {
          clanarina.setPreostaloDolasaka(clanarina.getPreostaloDolasaka() - 1);
          red = clanarina.uRed();
        }
        razlog = "";
        return;
      }
    }
  });
  return razlog;
}

void UpravljanjeClanarinama::osvjeziClanarine(std::time_t sada, const std::filesystem::path& putanja) {
  std::vector<std::string> redovi = SkladisteFajlova::procitajRedove(putanja);
  if (!osvjeziRedove(redovi, sada)) return;

  SkladisteFajlova::izmijeniRedove(putanja, [&](std::vector<std::string>& najnoviji) {
    osvjeziRedove(najnoviji, sada);
  });
}


std::string UpravljanjeClanarinama::opisStatusa(int clanId, std::time_t sada, const std::filesystem::path& putanja) {
  std::string opis = "nemate članarinu";
  for (const std::string& red : SkladisteFajlova::procitajRedove(putanja)) {
    Clanarina clanarina = Clanarina::izReda(red);
    if (clanarina.getClanId() != clanId || clanarina.getTip() == "personalni" || clanarina.getStatus() == "ceka") continue;

    if (clanarina.getStatus() == "zamrznuta") {
      return "zamrznuta, ponovo važi od " + vrijeme::formatirajDatum(clanarina.getKrajZamrzavanja());
    }

    if (clanarina.getStatus() == "aktivan" && clanarina.getDatumPocetka() > sada) {
      opis = "počinje " + vrijeme::formatirajDatum(clanarina.getDatumPocetka());
      continue;
    }

    bool naDane = clanarina.getTip() == "trajanje";
    if (clanarina.getStatus() == "aktivan" && !jeZavrsena(clanarina, sada)) {
      if (naDane) return "aktivna, važi do " + vrijeme::formatirajDatum(clanarina.getDatumIsteka());
      return "aktivna, preostalo dolazaka: " + std::to_string(clanarina.getPreostaloDolasaka());
    }

    if (naDane) opis = "istekla " + vrijeme::formatirajDatum(clanarina.getDatumIsteka());
    else opis = "istekla, iskoristili ste sve dolaske";
  }
  return opis;
}