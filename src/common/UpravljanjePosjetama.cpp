#include "UpravljanjePosjetama.h"
#include "SkladisteFajlova.h"
#include "UpravljanjeClanovima.h"
#include "Vrijeme.h"
#include <optional>
#include "UpravljanjeClanarinama.h"

namespace {
  // std::optional - clan ili nista
  std::optional<Clan> nadjiClana(const std::string& brojKartice, const std::filesystem::path& putanjaClanovi) {
    for(const Clan& clan : UpravljanjeClanovima::ucitajClanove(putanjaClanovi)) {
      if(clan.getBrojKartice() == brojKartice) return clan;
    }
    return std::nullopt;
  }

  bool trebaZatvoriti(const Posjeta& posjeta, std::time_t sada) {
    return posjeta.jePrisutan() && posjeta.getVrijemeUlaska() < sada && !vrijeme::istiDan(posjeta.getVrijemeUlaska(), sada);
  }

  std::time_t krajDana(std::time_t ulazak) {
    std::time_t kraj = 0;
    vrijeme::parsirajVrijeme(vrijeme::formatirajDatum(ulazak) + " 23:59", kraj);
    return kraj;
  }
}
std::vector<Posjeta> UpravljanjePosjetama::ucitajPosjete(const std::filesystem::path& putanja) {
  std::vector<Posjeta> posjete;
  for(const std::string& red : SkladisteFajlova::procitajRedove(putanja)) {
    posjete.push_back(Posjeta::izReda(red));
  }
  return posjete;
}

int UpravljanjePosjetama::brojPrisutnih(const std::filesystem::path& putanja) {
  int broj = 0;
  for (const Posjeta& posjeta : ucitajPosjete(putanja)) {
    if (posjeta.jePrisutan()) {
      broj++;
    }
  }
  return broj;
}


<<<<<<< HEAD
std::string UpravljanjePosjetama::obradiKarticu(const std::string& brojKartice, int maxKapacitet, const std::filesystem::path& putanjaPosjete, const std::filesystem::path& putanjaClanovi) {
=======
std::string UpravljanjePosjetama::obradiKarticu(const std::string& brojKartice, int maxKapacitet, const std::filesystem::path& putanjaPosjete,const std::filesystem::path& putanjaClanovi,const std::filesystem::path& putanjaClanarine)  {
>>>>>>> ec19ebd (#12 Provjera clanarine na ulazu)
  std::optional<Clan> clan = nadjiClana(brojKartice, putanjaClanovi);
  if (!clan.has_value()) {
    return "Greška: kartica " + brojKartice + " ne postoji.";
  }

  std::string poruka;
  SkladisteFajlova::izmijeniRedove(putanjaPosjete, [&](std::vector<std::string>& redovi) {
    std::time_t sada = vrijeme::trenutnoVrijeme();
    int prisutni = 0;
    int najveciId = 0;

    for (std::string& red : redovi) {
      Posjeta posjeta = Posjeta::izReda(red);
      if(posjeta.getId() > najveciId) najveciId = posjeta.getId();
      if(posjeta.jePrisutan()) prisutni++;
      if(posjeta.jePrisutan() && posjeta.getClanId() == clan->getId()) {
        posjeta.evidentirajIzlazak(sada);
        red = posjeta.uRed();
        poruka = "Izlazak je evidentiran. Doviđenja, " + clan->getIme() + "!";
        return;
      }
    }

    if(prisutni >= maxKapacitet) {
      poruka = "Ulaz odbijen, centar je trenutno pun.";
      return;
    }

      if (!imaPersonalniTreningDanas(clan->getId(), sada)) {
      std::string razlog = UpravljanjeClanarinama::iskoristiUlazak(clan->getId(), sada, putanjaClanarine);
      if (!razlog.empty()) {
        poruka = "Ulaz odbijen: " + razlog;
        return;
      }
    }

    Posjeta nova(najveciId + 1, clan->getId(), sada);
    redovi.push_back(nova.uRed());
    poruka = "Ulaz je dozvoljen. Dobro došli, " + clan->getIme() + "!";
  });
  return poruka;
}

<<<<<<< HEAD
void UpravljanjePosjetama::zatvoriNezatvorenePosjete(std::time_t sada, const std::filesystem::path& putanja) {
  bool imaStarih = false;
  for(const Posjeta& posjeta : ucitajPosjete(putanja)){
    if(trebaZatvoriti(posjeta, sada)) imaStarih = true;
  }

  if (!imaStarih) {
    return;
  }

  SkladisteFajlova::izmijeniRedove(putanja, [&](std::vector<std::string>& redovi) {
    for (std::string& red : redovi) {
      Posjeta posjeta = Posjeta::izReda(red);
      if(trebaZatvoriti(posjeta, sada)) {
        posjeta.evidentirajIzlazak(krajDana(posjeta.getVrijemeUlaska()));
        red = posjeta.uRed();
      }
    }
  });
=======
bool UpravljanjePosjetama::imaPersonalniTreningDanas(int /*clanId*/, std::time_t /*sada*/) {
  // Issue #21
  return false;
>>>>>>> ec19ebd (#12 Provjera clanarine na ulazu)
}