#include "Dogadjaji.h"
#include "Vrijeme.h"
#include "UpravljanjeClanarinama.h"
#include "ZamrzavanjeClanarine.h"

namespace dogadjaji {
  void obradiVremenskeDogadjaje() {
    std::time_t sada = vrijeme::trenutnoVrijeme();
    otkaziTreninge(sada);
    obradiIstekPonuda(sada);
    zatvoriStarePosjete(sada);
    ZamrzavanjeClanarine::azuriraj(sada);
    UpravljanjeClanarinama::osvjeziClanarine(sada);
  }

  void otkaziTreninge(std::time_t /*t*/) {
    // Issue #18: za zakazane treninge sa <= 3h do pocetka i provjera3hIzvrsena == false
    // provjeriti broj prijavljenih < min ILI UpravljanjeZamjenama::imaOtvorenZahtjevZaTrening(treningId);
    // pri otkazivanju pozvati UpravljanjeZamjenama::oznaciZahtjevKaoIstekao(treningId).
  }
  void obradiIstekPonuda(std::time_t /*t*/) {
    // Issue #16
  }
  void zatvoriStarePosjete(std::time_t /*t*/) {
    // Issue #13
  }
}

