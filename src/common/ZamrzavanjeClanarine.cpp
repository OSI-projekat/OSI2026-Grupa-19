#include "ZamrzavanjeClanarine.h"
#include "Clanarina.h"
#include "SkladisteFajlova.h"
#include "Vrijeme.h"
#include <optional>
#include <string>
#include <vector>
#include "Unos.h"
#include "UpravljanjeClanovima.h"
#include <iostream>

namespace {
  const int NAJVISE_DANA = 3650;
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

  // clanarina koju clan trenutno koristi (moze biti i vec zamrznuta)
  std::optional<Clanarina> nadjiTekucu(int clanId, std::time_t sada, const std::filesystem::path& putanja) {
    for (const std::string& red : SkladisteFajlova::procitajRedove(putanja)) {
      Clanarina clanarina = Clanarina::izReda(red);
      if (clanarina.getClanId() != clanId || clanarina.getTip() == "personalni") continue;
      if (clanarina.getStatus() != "aktivan" && clanarina.getStatus() != "zamrznuta") continue;
      if (clanarina.getDatumPocetka() > sada) continue;

      if(clanarina.getTip() == "trajanje" && clanarina.getDatumIsteka() <= sada) continue;
      
      if(clanarina.getTip() == "dolasci" && clanarina.getPreostaloDolasaka() <= 0) continue;

      return clanarina;
    }
    return std::nullopt;
  }

   std::optional<Clan> izaberiClana(const std::filesystem::path& putanja) {
    while (true) {
      std::string pojam = unos::unesiTekst("Broj kartice, korisničko ime, ime ili prezime (0 za povratak): ");
      if (pojam == "0") return std::nullopt;

      std::vector<Clan> nadjeni;
      for (const Clan& clan : UpravljanjeClanovima::ucitajClanove(putanja)) {
          if (clan.getBrojKartice() == pojam || clan.getKorisnickoIme() == pojam || clan.getIme() == pojam || clan.getPrezime() == pojam) {
          nadjeni.push_back(clan);
        }
      }
      if (nadjeni.empty()) {
        std::cout << "Greška: nije pronađen nijedan član.\n";
        continue;
      }

      std::vector<std::string> opcije;
      for (const Clan& clan : nadjeni) {
        opcije.push_back(clan.getBrojKartice() + " | " + clan.getIme() + " " + clan.getPrezime());
      }
      int izbor = unos::prikaziMeni("Pronađeni članovi", opcije, "Nova pretraga");
      if (izbor != 0) return nadjeni[izbor - 1];
    }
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
  std::time_t sada = vrijeme::trenutnoVrijeme();
  if (brojDana <= 0 || brojDana > NAJVISE_DANA) return false;
  if (pocetak < sada && !vrijeme::istiDan(pocetak, sada)) return false;
  bool uspjelo = false;
  SkladisteFajlova::izmijeniRedove(putanja, [&](std::vector<std::string>& redovi) {
    int clanId = 0;
    for (std::string& red : redovi) {
      Clanarina clanarina = Clanarina::izReda(red);

      if (clanarina.getId() == clanarinaId) {
        if (clanarina.getTip() != "trajanje") return;
        if (pocetak >= clanarina.getDatumIsteka()) return;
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

void ZamrzavanjeClanarine::prikazi(const std::filesystem::path& putanjaClanovi, const std::filesystem::path& putanjaClanarine) {
  std::cout << "\n=== Zamrzavanje članarine ===\n";
  std::optional<Clan> clan = izaberiClana(putanjaClanovi);
  if (!clan.has_value()) return;

  std::time_t sada = vrijeme::trenutnoVrijeme();
  std::optional<Clanarina> clanarina = nadjiTekucu(clan->getId(), sada, putanjaClanarine);
  if (!clanarina.has_value()) {
    std::cout << "Zamrzavanje nije moguće: član nema aktivnu članarinu ili je istekla.\n";
    unos::pauziraj();
    return;
  }

  // podaci o clanarini
  bool naDane = clanarina->getTip() == "trajanje";
  std::cout << "Član: " << clan->getIme() << " " << clan->getPrezime() << "\n";
  std::cout << "Paket: " << clanarina->getNazivPaketa() << "\n";
  if (naDane) std::cout << "Važi do: " << vrijeme::formatirajDatum(clanarina->getDatumIsteka()) << "\n";
  else std::cout << "Preostalo dolazaka: " << clanarina->getPreostaloDolasaka() << "\n";
  std::cout << "Zamrzavanje iskorišteno: " << (clanarina->jeZamrzavanjeIskoristeno() ? "da" : "ne") << "\n\n";

  if (!naDane) {
    std::cout << "Zamrzavanje nije moguće: paket sa brojem dolazaka nema datum isteka.\n";
    unos::pauziraj();
    return;
  }

  if (clanarina->jeZamrzavanjeIskoristeno()) {
    std::cout << "Zamrzavanje nije moguće: za ovaj paket je već iskorišteno.\n";
    unos::pauziraj();
    return;
  }

  // unos datuma, ponavlja se dok nije ispravan
  std::time_t pocetak = 0;
  while (true) {
    pocetak = unos::unesiDatum("Datum početka zamrzavanja: ");
    if (pocetak < sada && !vrijeme::istiDan(pocetak, sada)) {
      std::cout << "Greška: datum ne može biti u prošlosti.\n";
    }
    else if (naDane && pocetak >= clanarina->getDatumIsteka()) {
      std::cout << "Greška: članarina tada više ne važi.\n";
    }
    else break;
  }
  int brojDana = unos::unesiCijeliBroj("Broj dana: ", 1, NAJVISE_DANA);

  std::string pitanje = "Zamrznuti članarinu od " + vrijeme::formatirajDatum(pocetak) + ", broj dana: " + std::to_string(brojDana) + "?";
  if (unos::prikaziMeni(pitanje, {"Potvrdi"}, "Odustani") == 0) return;

  if (zamrzni(clanarina->getId(), pocetak, brojDana, putanjaClanarine)) {
    std::cout << "Zamrzavanje je sačuvano. Članarina ponovo važi od " << vrijeme::formatirajDatum(vrijeme::dodajDane(pocetak, brojDana)) << "\n";
    if (naDane) std::cout << "Novi datum isteka: " << vrijeme::formatirajDatum(vrijeme::dodajDane(clanarina->getDatumIsteka(), brojDana)) << "\n";
  }
  else {
    std::cout << "Greška: članarina je u međuvremenu promijenjena, pokušajte ponovo.\n";
  }
  unos::pauziraj();
}