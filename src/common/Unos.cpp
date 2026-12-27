#include "Unos.h"
#include <iostream>
#include <stdexcept>
#include <algorithm>
#include "Vrijeme.h"

#ifdef _WIN32
#define NOMINMAX
#include <conio.h>
#include <cwchar>
#include <windows.h>
#else
#include <termios.h>
#include <unistd.h>
#endif

namespace unos {
  void podesiKonzolu() {
    #ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    #ifdef ENABLE_VIRTUAL_TERMINAL_PROCESSING
    HANDLE izlaz = GetStdHandle(STD_OUTPUT_HANDLE);
    if (izlaz != INVALID_HANDLE_VALUE)
    {
        DWORD mod = 0;
        if (GetConsoleMode(izlaz, &mod))
        {
            SetConsoleMode(izlaz, mod | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
        }
    }
    #endif
    #endif
  }

  void ocistiEkran()
  {
      std::cout << "\033[2J\033[3J\033[H" << std::flush;
  }

  void pauziraj()
  {
      std::cout << "\nPritisnite Enter za nastavak..." << std::flush;
      std::string linija;
      if (!std::getline(std::cin, linija))
      {
          throw std::runtime_error("Unos je prekinut.");
      }
  }

  static std::string ukloniRazmake(const std::string &tekst) {
    std::size_t pocetak = tekst.find_first_not_of(" \t\r");
    if(pocetak == std::string::npos) return "";
    std::size_t kraj = tekst.find_last_not_of(" \t\r");
    return tekst.substr(pocetak, kraj - pocetak + 1);
  }

  static std::string procitajLiniju(const std::string &poruka) {
    std::cout << poruka;
    std::string linija;
    if(!std::getline(std::cin, linija)) throw std::runtime_error("Unos je prekinut.");
    return ukloniRazmake(linija);
  }
  int unesiCijeliBroj(const std::string &poruka, int najmanji, int najveci) {
  while(true){
    std::string linija = procitajLiniju(poruka);
    std::size_t procitano = 0;
    try {
      int broj = std::stoi(linija, &procitano);
      if(procitano != linija.size() || broj < najmanji || broj > najveci) {
        std::cout << "Greška: unesite broj od " << najmanji << " do " << najveci << std::endl;
        continue;
      }
      else 
      return broj;
    }
    catch(const std::invalid_argument &) {
      std::cout << "Greška: unesite cijeli broj.\n";
    }

    catch(const std::out_of_range &) {
      std::cout << "Greška: broj je izvan opsega.\n";
     }
    }
  }

  std::string unesiOpcioniTekst(const std::string &poruka) {
    return procitajLiniju(poruka);
  }

  std::string unesiTekst(const std::string &poruka) {
    while(true){
      std::string linija = procitajLiniju(poruka);
      if(linija.empty()) std::cout <<"Greška: polje ne smije biti prazno.\n";
      else return linija;
    }
  }

  static void obrisiPosljednjiUtf8Znak(std::string &tekst)
  {
      while (!tekst.empty())
      {
          unsigned char bajt = static_cast<unsigned char>(tekst.back());
          tekst.pop_back();
          if ((bajt & 0xC0) != 0x80)
          {
              break;
          }
      }
  }

  static std::string procitajSkrivenuLiniju(const std::string &poruka)
  {
      std::cout << poruka << std::flush;
      std::string lozinka;

      #ifdef _WIN32
      while (true)
      {
          wint_t znak = _getwch();
          if (znak == 3)
          {
              std::cout << '\n';
              throw std::runtime_error("Unos je prekinut.");
          }
          if (znak == L'\r' || znak == L'\n')
          {
              std::cout << '\n';
              break;
          }
          if (znak == 0 || znak == 224)
          {
              // Specijalni tasteri (npr. strelice) šalju dva koda
              _getwch();
              continue;
          }
          if (znak == L'\b' || znak == 127)
          {
              if (!lozinka.empty())
              {
                  obrisiPosljednjiUtf8Znak(lozinka);
                  std::cout << "\b \b" << std::flush;
              }
              continue;
          }
          if (znak >= 32)
          {
              wchar_t sirokiZnak = static_cast<wchar_t>(znak);
              char utf8Bafer[8] = {};
              int duzina = WideCharToMultiByte(
                  CP_UTF8, 0, &sirokiZnak, 1, utf8Bafer, static_cast<int>(sizeof(utf8Bafer)), nullptr, nullptr);
              if (duzina > 0)
              {
                  lozinka.append(utf8Bafer, static_cast<std::size_t>(duzina));
                  std::cout << '*' << std::flush;
              }
          }
      }
      #else
      if (!isatty(STDIN_FILENO))
      {
          if (!std::getline(std::cin, lozinka))
          {
              throw std::runtime_error("Unos je prekinut.");
          }
          return ukloniRazmake(lozinka);
      }

      struct TerminalCuvar
      {
          termios stariMod;
          bool aktivan;

          TerminalCuvar() : stariMod{}, aktivan(false)
          {
              if (tcgetattr(STDIN_FILENO, &this->stariMod) == 0)
              {
                  termios noviMod = this->stariMod;
                  noviMod.c_lflag &= static_cast<tcflag_t>(~(ICANON | ECHO));
                  if (tcsetattr(STDIN_FILENO, TCSANOW, &noviMod) == 0)
                  {
                      this->aktivan = true;
                  }
              }
          }

          ~TerminalCuvar()
          {
              if (this->aktivan)
              {
                  tcsetattr(STDIN_FILENO, TCSANOW, &this->stariMod);
              }
          }
      };

      TerminalCuvar cuvar;
      while (true)
      {
          char znak = 0;
          ssize_t procitano = read(STDIN_FILENO, &znak, 1);
          if (procitano <= 0 || znak == 4)
          {
              std::cout << '\n';
              throw std::runtime_error("Unos je prekinut.");
          }
          if (znak == '\n' || znak == '\r')
          {
              std::cout << '\n';
              break;
          }
          if (znak == 127 || znak == '\b')
          {
              if (!lozinka.empty())
              {
                  obrisiPosljednjiUtf8Znak(lozinka);
                  std::cout << "\b \b" << std::flush;
              }
              continue;
          }
          if (znak == 27)
          {
              continue;
          }
          unsigned char bajt = static_cast<unsigned char>(znak);
          if (bajt >= 32)
          {
              lozinka.push_back(znak);
              if ((bajt & 0xC0) != 0x80)
              {
                  std::cout << '*' << std::flush;
              }
          }
      }
      #endif

      return lozinka;
  }

  std::string unesiLozinku(const std::string &poruka)
  {
      while (true)
      {
          std::string linija = procitajSkrivenuLiniju(poruka);
          if (linija.empty())
          {
              std::cout << "Greška: polje ne smije biti prazno.\n";
          }
          else
          {
              return linija;
          }
      }
  }

  double unesiDecimalniBroj(const std::string &poruka, double najmanji, double najveci) {
    while(true){
    std::string linija = procitajLiniju(poruka);
    std::replace(linija.begin(), linija.end(), ',', '.');
    if(linija.find_first_not_of("0123456789.-") != std::string::npos) { std::cout << "Greška: unesite broj, npr. 49,50.\n";
      continue;
    }
    std::size_t procitano = 0;
    try {
      double broj = std::stod(linija, &procitano);
      if(procitano != linija.size() || broj < najmanji || broj > najveci) {
        std::cout << "Greška: unesite broj od " << najmanji << " do " << najveci << std::endl;
        continue;
      }
      else 
      return broj;
    }
    catch(const std::invalid_argument &) {
      std::cout << "Greška: unesite broj, npr. 49,50.\n";
    }

    catch(const std::out_of_range &) {
      std::cout << "Greška: broj je izvan opsega.\n";
     }
    }
  }

  std::time_t unesiDatum(const std::string &poruka) {
    while(true) {
      std::string linija = procitajLiniju(poruka);
      std::time_t rezultat = 0;
      if(vrijeme::parsirajDatum(linija, rezultat)) return rezultat;
      else std::cout << "Greška: datum nije ispravan. Primjer: 25.12.2026.\n";
    }
  }
  
  std::time_t unesiDatumIVrijeme(const std::string &poruka) {
    while(true){
      std::string linija = procitajLiniju(poruka);
      std::time_t rezultat = 0;
      if(vrijeme::parsirajVrijeme(linija, rezultat)) return rezultat;
      else std::cout << "Greška: datum nije ispravan. Primjer: 25.12.2026. 18:00\n";
    }
  }

  int prikaziMeni(const std::string &naslov, const std::vector<std::string> &opcije, const std::string &nultaOpcija) {
    std::cout << "\n=== " << naslov << " ===\n";
    for(std::size_t i = 0; i < opcije.size(); i++){
      std::cout << i + 1 << " - " << opcije[i] << std::endl;
    }
    std::cout << "0 - " << nultaOpcija << std::endl;
    int izbor = unesiCijeliBroj("Izbor: ", 0, static_cast<int>(opcije.size()));
    ocistiEkran();
    return izbor;
  }
}

