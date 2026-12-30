#include "Dogadjaji.h"
#include "OtkazivanjeTreninga.h"
#include "UpravljanjeClanarinama.h"
#include "UpravljanjePosjetama.h"
#include "UpravljanjePrijavamaGrupnih.h"
#include "UpravljanjePrisustvom.h"
#include "Vrijeme.h"
#include "ZamrzavanjeClanarine.h"

namespace dogadjaji
{
void obradiVremenskeDogadjaje()
{
    std::time_t sada = vrijeme::trenutnoVrijeme();
    otkaziTreninge(sada);
    obradiIstekPonuda(sada);
    zatvoriStarePosjete(sada);
    ZamrzavanjeClanarine::azuriraj(sada);
    UpravljanjeClanarinama::osvjeziClanarine(sada);
    UpravljanjePrisustvom::azurirajNedolaskeIZabrane(sada);
}

void otkaziTreninge(std::time_t t)
{
    OtkazivanjeTreninga::provjeriOtkazivanjeTreninga(t);
}
void obradiIstekPonuda(std::time_t t)
{
    UpravljanjePrijavamaGrupnih::obradiIstekPonuda(t);
}
void zatvoriStarePosjete(std::time_t t)
{
    UpravljanjePosjetama::zatvoriNezatvorenePosjete(t);
}
} // namespace dogadjaji