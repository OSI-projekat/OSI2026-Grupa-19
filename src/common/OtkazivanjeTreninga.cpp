#include "OtkazivanjeTreninga.h"
#include "Dogadjaji.h"
#include "GrupniTrening.h"
#include "ListaCekanja.h"
#include "Obavjestenje.h"
#include "PrijavaGrupnog.h"
#include "SkladisteFajlova.h"
#include "Unos.h"
#include "UpravljanjeGrupnimTreninzima.h"
#include "UpravljanjePrijavamaGrupnih.h"
#include "UpravljanjeZamjenama.h"
#include "Vrijeme.h"
#include <iostream>
#include <map>
#include <string>
#include <vector>
#include <set>

namespace {
  // do pocetka je ostalo 3 sata ili manje, a provjera jos nije uradjena
  bool trebaProvjeriti(const GrupniTrening& trening, std::time_t sada) {
    if (trening.getStatus() != "zakazan" || trening.jeProvjera3hIzvrsena()) return false;
    return trening.getDatumIVrijemePocetka() - sada <= 3 * 60 * 60;
  }

  bool trebaOtkazati(const GrupniTrening& trening, const std::set<int>& saZahtjevom) {
    std::vector<std::string> prijavljeni = UpravljanjeGrupnimTreninzima::getPrijavljeneClanove(trening.getId());
    if (prijavljeni.size() < trening.getMinUcesnika()) return true;

    return saZahtjevom.count(trening.getId()) > 0;
  }

  std::string opisTreninga(const GrupniTrening& trening) {
    return "'" + trening.getTipTreninga() + "' (ID: " + std::to_string(trening.getId()) + ", " + vrijeme::formatirajVrijeme(trening.getDatumIVrijemePocetka()) + ")";
  }

  void posaljiObavjestenja(const GrupniTrening& trening, std::time_t sada) {
    std::string poruka = "Grupni trening " + opisTreninga(trening) + " je otkazan.";
    Obavjestenje::posaljiObavjestenje(trening.getKorisnickoImeTrenera(), "trener", poruka, sada);

    std::string porukaPrijavljenom = poruka + " Drugi termin možete izabrati u meniju Grupni treninzi, opcija Otkazani treninzi.";
    for (const std::string& clanId : UpravljanjeGrupnimTreninzima::getPrijavljeneClanove(trening.getId())) {
      Obavjestenje::posaljiObavjestenje(clanId, "clan", porukaPrijavljenom, sada);
    }

    for (const std::string& clanId : UpravljanjeGrupnimTreninzima::getClanoveNaListiCekanja(trening.getId())) {
      Obavjestenje::posaljiObavjestenje(clanId, "clan", poruka, sada);
    }
  }

  // treninzi na koje je clan prijavljen
  std::set<int> treninziClana(int clanId) {
    std::set<int> treninzi;
    for (const PrijavaGrupnog& prijava : UpravljanjePrijavamaGrupnih::ucitajPrijave()) {
      if (prijava.getClanId() == clanId && prijava.getStatus() == "prijavljen") treninzi.insert(prijava.getTreningId());
    }
    return treninzi;
  }

  // otkazani treninzi na koje je clan bio prijavljen
  std::vector<GrupniTrening> nadjiOtkazane(int clanId) {
    std::vector<GrupniTrening> otkazani;
    std::set<int> prijavljen = treninziClana(clanId);
    for (const GrupniTrening& trening : UpravljanjeGrupnimTreninzima::ucitajTreninge()) {
      if (trening.getStatus() == "otkazan" && prijavljen.count(trening.getId()) > 0) otkazani.push_back(trening);
    }
    return otkazani;
  }

  // drugi termini istog tipa na kojima ima slobodnog mjesta
  std::vector<GrupniTrening> nadjiSlobodne(int clanId, const std::string& tipTreninga) {
    std::vector<GrupniTrening> slobodni;
    std::time_t sada = vrijeme::trenutnoVrijeme();

    // fajlovi se citaju samo jednom, prije petlje
    std::set<int> prijavljen;
    std::map<int, unsigned int> brojPrijavljenih;
    for (const PrijavaGrupnog& prijava : UpravljanjePrijavamaGrupnih::ucitajPrijave()) {
      if (prijava.getStatus() != "prijavljen") continue;
      brojPrijavljenih[prijava.getTreningId()]++;
      if (prijava.getClanId() == clanId) prijavljen.insert(prijava.getTreningId());
    }

    std::set<int> imaCekanje;
    for (const ListaCekanja& zapis : UpravljanjePrijavamaGrupnih::ucitajListuCekanja()) {
      if (zapis.getStatus() == "ceka" || zapis.getStatus() == "ponudjeno") imaCekanje.insert(zapis.getTreningId());
    }

    for (const GrupniTrening& trening : UpravljanjeGrupnimTreninzima::ucitajTreninge()) {
      if (trening.getStatus() != "zakazan" || trening.getTipTreninga() != tipTreninga) continue;
      if (trening.getDatumIVrijemePocetka() <= sada || prijavljen.count(trening.getId()) > 0) continue;

      // ako neko vec ceka mjesto, termin nije slobodan
      if (imaCekanje.count(trening.getId()) > 0) continue;
      if (brojPrijavljenih[trening.getId()] >= trening.getMaxUcesnika()) continue;

      slobodni.push_back(trening);
    }
    return slobodni;
  }

  // clan je odlucio, pa mu se ovaj trening vise ne nudi
  void zatvoriPrijavu(int clanId, int treningId) {
    SkladisteFajlova::izmijeniRedove("data/prijave_grupnih.txt", [&](std::vector<std::string>& redovi) {
      for (std::string& red : redovi) {
        PrijavaGrupnog prijava = PrijavaGrupnog::izReda(red);
        if (prijava.getClanId() != clanId || prijava.getTreningId() != treningId || prijava.getStatus() != "prijavljen") continue;

        prijava.setStatus("odjavljen");
        red = prijava.uRed();
      }
    });
  }

  void prebaciClana(int clanId, const GrupniTrening& otkazan) {
    std::vector<GrupniTrening> slobodni = nadjiSlobodne(clanId, otkazan.getTipTreninga());
    if (slobodni.empty()) {
      std::cout << "Trenutno nema drugih slobodnih termina za trening '" << otkazan.getTipTreninga() << "'.\n";
      return;
    }

    std::vector<std::string> opcije;
    for (const GrupniTrening& trening : slobodni) opcije.push_back(opisTreninga(trening));
    int izbor = unos::prikaziMeni("Slobodni termini", opcije, "Povratak");
    if (izbor == 0) return;

    dogadjaji::obradiVremenskeDogadjaje();
    std::string poruka;
    if (UpravljanjePrijavamaGrupnih::prijaviClanaNaTrening(clanId, slobodni[izbor - 1].getId(), poruka)) {
      zatvoriPrijavu(clanId, otkazan.getId());
    }
    std::cout << poruka << "\n";
  }
}

void OtkazivanjeTreninga::provjeriOtkazivanjeTreninga(std::time_t sada) {
  bool imaPosla = false;
  for (const GrupniTrening& trening : UpravljanjeGrupnimTreninzima::ucitajTreninge()) {
    if (trebaProvjeriti(trening, sada)) imaPosla = true;
  }
  if (!imaPosla) return;

  // zahtjevi se citaju prije zakljucavanja treninga, da dva programa ne bi cekala jedan drugog
  std::set<int> saZahtjevom;
  for (const ZahtjevZamjene& zahtjev : UpravljanjeZamjenama::ucitajZahtjeve()) {
    if (zahtjev.getStatus() == "otvoren") saZahtjevom.insert(zahtjev.getTreningId());
  }

  std::vector<GrupniTrening> otkazani;
  SkladisteFajlova::izmijeniRedove("data/grupni_treninzi.txt", [&](std::vector<std::string>& redovi) {
    for (std::string& red : redovi) {
      GrupniTrening trening = GrupniTrening::izReda(red);
      if (!trebaProvjeriti(trening, sada)) continue;

      trening.setProvjera3hIzvrsena(true);
      if (trebaOtkazati(trening, saZahtjevom)) {
        trening.setStatus("otkazan");
        otkazani.push_back(trening);
      }
      red = trening.uRed();
    }
  });

  for (const GrupniTrening& trening : otkazani) {
    UpravljanjeZamjenama::oznaciZahtjevKaoIstekao(trening.getId());
    posaljiObavjestenja(trening, sada);
  }
}

void OtkazivanjeTreninga::prikaziOtkazane(int clanId) {
  std::vector<GrupniTrening> otkazani = nadjiOtkazane(clanId);
  if (otkazani.empty()) {
    std::cout << "Nemate otkazanih treninga.\n";
    return;
  }

  std::vector<std::string> opcije;
  for (const GrupniTrening& trening : otkazani) opcije.push_back(opisTreninga(trening));
  int izbor = unos::prikaziMeni("Otkazani treninzi", opcije, "Povratak");
  if (izbor == 0) return;

  GrupniTrening otkazan = otkazani[izbor - 1];
  izbor = unos::prikaziMeni("Otkazan je trening " + opisTreninga(otkazan), {"Prebaci se na drugi termin", "Ne želim prebacivanje"}, "Povratak");
  if (izbor == 1) {
    prebaciClana(clanId, otkazan);
  }
  if (izbor == 2) {
    zatvoriPrijavu(clanId, otkazan.getId());
    std::cout << "Obavještenje je zatvoreno.\n";
  }
}