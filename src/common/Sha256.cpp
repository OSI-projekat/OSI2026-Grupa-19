#include "Sha256.h"
#include <cstddef>
#include <cstdint>
#include <iomanip>
#include <sstream>
// SHA-256 standard FIPS 180-4
namespace sha256 {
  // Konstante propisane standardom
  static const std::uint32_t K[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
    0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2
  };

  static std::uint32_t rotiraj(std::uint32_t x, int n) {
    return (x >> n) | (x << (32 - n));
  }

  std::string izracunaj(const std::string &tekst) {
    // 1. Dopuna: bit 1, zatim nule, na kraju duzina u bitovima (8 bajtova)
    std::string poruka = tekst;
    std::uint64_t duzina = static_cast<std::uint64_t>(tekst.size()) * 8;
    poruka += static_cast<char>(0x80);
    while (poruka.size() % 64 != 56) poruka += '\0';
    for (int i = 7; i >= 0; i--) poruka += static_cast<char>((duzina >> (i * 8)) & 0xff);

    // 2. Pocetne vrijednosti propisane standardom
    std::uint32_t h[8] = {
      0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19
    };

    // 3. Obrada bloka po bloka (po 64 bajta)
    for (std::size_t pocetak = 0; pocetak < poruka.size(); pocetak += 64) {
      std::uint32_t w[64];
      for (std::size_t i = 0; i < 16; i++) {
        w[i] = 0;
        for (std::size_t j = 0; j < 4; j++) {
          w[i] = (w[i] << 8) | static_cast<unsigned char>(poruka[pocetak + i * 4 + j]);
        }
      }
      for (int i = 16; i < 64; i++) {
        std::uint32_t s0 = rotiraj(w[i - 15], 7) ^ rotiraj(w[i - 15], 18) ^ (w[i - 15] >> 3);
        std::uint32_t s1 = rotiraj(w[i - 2], 17) ^ rotiraj(w[i - 2], 19) ^ (w[i - 2] >> 10);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
      }

      std::uint32_t r[8];
      for (int i = 0; i < 8; i++) r[i] = h[i];

      for (int i = 0; i < 64; i++) {
        std::uint32_t s1 = rotiraj(r[4], 6) ^ rotiraj(r[4], 11) ^ rotiraj(r[4], 25);
        std::uint32_t izbor = (r[4] & r[5]) ^ (~r[4] & r[6]);
        std::uint32_t t1 = r[7] + s1 + izbor + K[i] + w[i];
        std::uint32_t s0 = rotiraj(r[0], 2) ^ rotiraj(r[0], 13) ^ rotiraj(r[0], 22);
        std::uint32_t vecina = (r[0] & r[1]) ^ (r[0] & r[2]) ^ (r[1] & r[2]);
        std::uint32_t t2 = s0 + vecina;
        for (int j = 7; j > 0; j--) r[j] = r[j - 1];
        r[4] += t1;
        r[0] = t1 + t2;
      }

      for (int i = 0; i < 8; i++) h[i] += r[i];
    }

    // 4. Ispis u heksadecimalnom obliku (64 znaka)
    std::ostringstream izlaz;
    for (int i = 0; i < 8; i++) izlaz << std::hex << std::setw(8) << std::setfill('0') << h[i];
    return izlaz.str();
  }
}