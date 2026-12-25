#include "Lozinka.h"
#include "Sha256.h"
#include <iomanip>
#include <random>
#include <sstream>
#include <cctype>

namespace lozinka {
  static std::string napraviSo() {
    std::random_device slucajno;
    std::ostringstream tok;
    for(int i = 0; i < 4; i++) tok << std::hex << std::setw(8) << std::setfill('0') << slucajno();
    return tok.str();
  }

  bool jeIspravna(const std::string &tekst){
    int brojZnakova = 0;
    bool imaSlovo = false;
    bool imaBroj = false;
    for(char c: tekst){
      unsigned char znak = static_cast<unsigned char>(c);
      if(znak < 128 || znak >=192) brojZnakova++;
      if(std::isdigit(znak)) imaBroj = true;
      if(std::isalpha(znak) || znak >= 128) imaSlovo = true;
    }
    return brojZnakova>=8 && imaSlovo && imaBroj;
  }

  std::string hesiraj(const std::string &tekst) {
    std::string so = napraviSo();
    return so + ":" + sha256::izracunaj(so + tekst);
  }

    bool provjeri(const std::string &tekst, const std::string &sacuvano) {
      std::size_t mjesto = sacuvano.find(":");
      if(mjesto == std::string::npos) return false;
      std::string so = sacuvano.substr(0, mjesto);
      std::string noviHes = so + ":" + sha256::izracunaj(so + tekst);
      if(noviHes == sacuvano) return true;
      else return false;
    }
}