#include "Dogadjaji.h"
#include "Vrijeme.h"
#include "UpravljanjeClanarinama.h"

namespace dogadjaji {
  void obradiVremenskeDogadjaje() {
    std::time_t sada = vrijeme::trenutnoVrijeme();
    otkaziTreninge(sada);
    obradiIstekPonuda(sada);
    zatvoriStarePosjete(sada);
    UpravljanjeClanarinama::osvjeziClanarine(sada);
  }

  void otkaziTreninge(std::time_t /*t*/) {
    // Issue #18
  }
  void obradiIstekPonuda(std::time_t /*t*/) {
    // Issue #16
  }
  void zatvoriStarePosjete(std::time_t /*t*/) {
    // Issue #13
  }
}

