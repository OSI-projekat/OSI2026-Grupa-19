#include "Posjeta.h"
#include "FormatPodatka.h"
#include "Vrijeme.h"
#include <stdexcept>
#include <vector>

namespace {
  int procitajCijeliBroj(const std::string& tekst) {
    std::size_t procitano = 0;
    int broj = std::stoi(tekst, &procitano);
    if (procitano != tekst.size()) {
      throw std::invalid_argument("Neispravan broj u fajlu sa posjetama: " + tekst);
    }
    return broj;
  }

  std::time_t procitajVrijeme(const std::string& tekst) {
    std::time_t rezultat = 0;
    if (!vrijeme::parsirajVrijeme(tekst, rezultat)) {
      throw std::invalid_argument("Neispravno vrijeme u fajlu sa posjetama: " + tekst);
    }
    return rezultat;
  }
}

Posjeta::Posjeta(int idPosjete, int idClana, std::time_t ulazak, std::time_t izlazak) : id(idPosjete), clanId(idClana), vrijemeUlaska(ulazak), vrijemeIzlaska(0) {
  if (idPosjete <= 0 || idClana <= 0){
    throw std::invalid_argument("ID posjete i ID člana moraju biti pozitivni brojevi.");
  }
  if (ulazak <= 0) {
    throw std::invalid_argument("Vrijeme ulaska nije ispravno.");
  }
  if (izlazak != 0){
    this->evidentirajIzlazak(izlazak);
  }
}
  // getteri
  int Posjeta::getId() const {
    return this->id;
  }
  int Posjeta::getClanId() const {
    return this->clanId;
  }
  std::time_t Posjeta::getVrijemeUlaska() const {
    return this->vrijemeUlaska;
  }
  std::time_t Posjeta::getVrijemeIzlaska() const {
    return this->vrijemeIzlaska;
  }

  // metode
  bool Posjeta::jePrisutan() const {
    return this->vrijemeIzlaska==0;
  }

  void Posjeta::evidentirajIzlazak(std::time_t izlazak) {
    if(!this->jePrisutan()) throw std::invalid_argument("Izlazak je već evidentiran."); 
    else if (izlazak < this->vrijemeUlaska) throw std::invalid_argument("Izlazak ne može biti prije ulaska.");
    else 
    this->vrijemeIzlaska = izlazak;
  }

  std::string Posjeta::uRed() const {
    return FormatPodatka::spojiRed({
      std::to_string(this->id), std::to_string(clanId), vrijeme::formatirajVrijeme(this->vrijemeUlaska), this->jePrisutan() ? "" : vrijeme::formatirajVrijeme(this->vrijemeIzlaska)
    }); 
  }

  Posjeta Posjeta::izReda(const std::string& linija) {
    std::vector<std::string> polja = FormatPodatka::razdvojiRed(linija);

    if(polja.size() != 4) throw std::invalid_argument("Neispravan format reda za posjetu.");
    
    std::time_t izlazak = 0;
    if(!polja[3].empty()) izlazak = procitajVrijeme(polja[3]);
    
    return Posjeta(procitajCijeliBroj(polja[0]), procitajCijeliBroj(polja[1]), procitajVrijeme(polja[2]), izlazak);
  }