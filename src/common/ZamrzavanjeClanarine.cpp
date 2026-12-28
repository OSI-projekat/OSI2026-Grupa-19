#include "ZamrzavanjeClanarine.h"
#include "Clanarina.h"
#include "SkladisteFajlova.h"
#include "Vrijeme.h"
#include <string>
#include <vector>

namespace {
  // status koji clanarina treba da ima u ovom trenutku
  std::string odrediStatus(const Clanarina& clanarina, std::time_t sada) {
    // zamrzavanje je u toku
    if (clanarina.getStatus() == "aktivan" && clanarina.getPocetakZamrzavanja() <= sada && sada < clanarina.getKrajZamrzavanja()) return "zamrznuta";

    if(clanarina.getStatus() == "zamrznuta" && clanarina.getKrajZamrzavanja() <= sada) return "aktivan";

    return clanarina.getStatus();
  }

    bool azurirajRedove(std::vector<std::string>& redovi, std::time_t sada) {
    bool promijenjeno = false;
    for (std::string& red : redovi) {
      Clanarina clanarina = Clanarina::izReda(red);
      std::string status = odrediStatus(clanarina, sada);
      if (status == clanarina.getStatus()) continue;

      clanarina.setStatus(status);
      red = clanarina.uRed();
      promijenjeno = true;
    }
    return promijenjeno;
  }
}

void ZamrzavanjeClanarine::azuriraj(std::time_t sada, const std::filesystem::path& putanja) {
  std::vector<std::string> redovi = SkladisteFajlova::procitajRedove(putanja);
  if (!azurirajRedove(redovi, sada)) return;

   SkladisteFajlova::izmijeniRedove(putanja, [&](std::vector<std::string>& najnoviji) {
    azurirajRedove(najnoviji, sada);
  });
}

bool ZamrzavanjeClanarine::zamrzni(int clanarinaId, std::time_t pocetak, int brojDana, const std::filesystem::path& putanja) {
  bool uspjelo = false;
  SkladisteFajlova::izmijeniRedove(putanja, [&](std::vector<std::string>& redovi) {
    int clanId = 0;
    for (std::string& red : redovi) {
      Clanarina clanarina = Clanarina::izReda(red);

      if (clanarina.getId() == clanarinaId) {
        if (clanarina.getStatus() != "aktivan" || clanarina.jeZamrzavanjeIskoristeno()) return;

        clanarina.setZamrzavanje(pocetak, vrijeme::dodajDane(pocetak, brojDana));
        if (clanarina.getTip() == "trajanje") {
          clanarina.setDatumIsteka(vrijeme::dodajDane(clanarina.getDatumIsteka(), brojDana));
          clanId = clanarina.getClanId();
        }
        clanarina.setStatus(odrediStatus(clanarina, vrijeme::trenutnoVrijeme()));
        red = clanarina.uRed();
        uspjelo = true;
      }
      // clanarine koje cekaju iza nje pomjeraju se za isti broj dana
      else if (clanId != 0 && clanarina.getClanId() == clanId && clanarina.getStatus() == "ceka" && clanarina.getTip() != "personalni") {
        clanarina.setDatumPocetka(vrijeme::dodajDane(clanarina.getDatumPocetka(), brojDana));
        if (clanarina.getTip() == "trajanje") {
          clanarina.setDatumIsteka(vrijeme::dodajDane(clanarina.getDatumIsteka(), brojDana));
        }
        red = clanarina.uRed();
      }
    }
  });
  return uspjelo;
}