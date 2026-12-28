#include "Dogadjaji.h"
#include "UpravljanjePrijavamaGrupnih.h"
#include "Vrijeme.h"
#include "ZamrzavanjeClanarine.h"
#include "UpravljanjePosjetama.h"

namespace dogadjaji {
  void obradiVremenskeDogadjaje() {
    std::time_t sada = vrijeme::trenutnoVrijeme();
    otkaziTreninge(sada);
    obradiIstekPonuda(sada);
    zatvoriStarePosjete(sada);
    ZamrzavanjeClanarine::azuriraj(sada);
  }

  void otkaziTreninge(std::time_t /*t*/) {
    // Issue #18
  }
  void obradiIstekPonuda(std::time_t t) {
    UpravljanjePrijavamaGrupnih::obradiIstekPonuda(t);
  }
    void zatvoriStarePosjete(std::time_t t) {
    UpravljanjePosjetama::zatvoriNezatvorenePosjete(t);
  }
}

