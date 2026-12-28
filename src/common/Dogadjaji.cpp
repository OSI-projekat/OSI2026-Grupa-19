#include "Dogadjaji.h"
#include "UpravljanjePrijavamaGrupnih.h"
#include "Vrijeme.h"
<<<<<<< HEAD
#include "ZamrzavanjeClanarine.h"
#include "UpravljanjePosjetama.h"
=======
#include "UpravljanjeClanarinama.h"
>>>>>>> ebcb668 (#12 Automatska aktivacija i istek clanarina)

namespace dogadjaji {
  void obradiVremenskeDogadjaje() {
    std::time_t sada = vrijeme::trenutnoVrijeme();
    otkaziTreninge(sada);
    obradiIstekPonuda(sada);
    zatvoriStarePosjete(sada);
<<<<<<< HEAD
    ZamrzavanjeClanarine::azuriraj(sada);
=======
    UpravljanjeClanarinama::osvjeziClanarine(sada);
>>>>>>> ebcb668 (#12 Automatska aktivacija i istek clanarina)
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

