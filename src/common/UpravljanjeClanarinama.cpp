#include "UpravljanjeClanarinama.h"
#include "Clanarina.h"
#include "SkladisteFajlova.h"
#include "Vrijeme.h"
#include <vector>

std::string UpravljanjeClanarinama::iskoristiUlazak(int clanId, std::time_t sada, const std::filesystem::path& putanja) {
  std::string razlog = "nemate aktivnu članarinu.";
  int sat = vrijeme::satUDanu(sada);

  SkladisteFajlova::izmijeniRedove(putanja, [&](std::vector<std::string>& redovi) {
    for (std::string& red : redovi) {
      Clanarina clanarina = Clanarina::izReda(red);

      // preskoci tudje, one koje cekaju i personalne pakete
      if (clanarina.getClanId() != clanId || clanarina.getStatus() == "ceka" || clanarina.getTip() == "personalni") continue;

      if (clanarina.getTip() == "trajanje" && clanarina.getDatumIsteka() <= sada) {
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