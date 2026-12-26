#pragma once
#include <string>

namespace lozinka {
  bool jeIspravna(const std::string &tekst);
  std::string hesiraj(const std::string &tekst);
  bool provjeri(const std::string &tekst, const std::string &sacuvano);
}