#include "Dogadjaji.h"
#include "Vrijeme.h"

void obradiVremenskeDogadjaje() {
  std::time_t vrijeme = trenutnoVrijeme();
  otkaziTreninge(vrijeme);
  obradiIstekPonuda(vrijeme);
  zatvoriStarePosjete(vrijeme);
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