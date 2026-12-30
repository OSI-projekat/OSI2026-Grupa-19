#pragma once
#include <ctime>

class OtkazivanjeTreninga {
  public:
    static void provjeriOtkazivanjeTreninga(std::time_t sada);
    static void prikaziOtkazane(int clanId);
};