#pragma once
#include <ctime>

namespace dogadjaji {
  void obradiVremenskeDogadjaje();
  // Implementirati u okviru issues: #18, #16, #13 redom
  void otkaziTreninge(std::time_t t);
  void obradiIstekPonuda(std::time_t t);
  void zatvoriStarePosjete(std::time_t t);
}

