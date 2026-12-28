#pragma once
#include <ctime>
#include <string>

class Posjeta{
  private:
    int id;
    int clanId;
    std::time_t vrijemeUlaska;
    std::time_t vrijemeIzlaska;
  public:
    Posjeta(int idPosjete, int idClana, std::time_t ulazak, std::time_t izlazak = 0);

    int getId() const;
    int getClanId() const;
    std::time_t getVrijemeUlaska() const;
    std::time_t getVrijemeIzlaska() const;
    bool jePrisutan() const;
    void evidentirajIzlazak(std::time_t izlazak);
    std::string uRed() const;
    static Posjeta izReda(const std::string& linija);
};