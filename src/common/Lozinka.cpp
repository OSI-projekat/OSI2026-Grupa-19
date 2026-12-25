#include "Lozinka.h"
#include <cctype>

namespace lozinka {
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
}