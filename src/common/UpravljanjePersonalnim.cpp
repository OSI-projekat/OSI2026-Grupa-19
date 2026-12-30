#include "UpravljanjePersonalnim.h"
#include "Clan.h"
#include "Clanarina.h"
#include "Dogadjaji.h"
#include "Obavjestenje.h"
#include "SkladisteFajlova.h"
#include "TerminDostupnosti.h"
#include "Unos.h"
#include "UpravljanjeClanovima.h"
#include "UpravljanjeDostupnoscu.h"
#include "UpravljanjeZaposlenima.h"
#include "Vrijeme.h"
#include "Zaposleni.h"

#include <algorithm>
#include <iomanip>
#include <iostream>
#include <set>
#include <sstream>
#include <stdexcept>
#include <unordered_map>

namespace
{
    constexpr double DVADESET_CETIRI_SATA_SEKUNDI = 24.0 * 3600.0;

    std::string formatirajSatIMinut(std::time_t vrijeme)
    {
        std::tm* lokalno = std::localtime(&vrijeme);
        if (lokalno == nullptr)
        {
            throw std::runtime_error("Greška pri formatiranju vremena.");
        }
        std::ostringstream tok;
        tok << std::put_time(lokalno, "%H:%M");
        return tok.str();
    }

    std::string formatirajTerminTekst(const TerminDostupnosti& termin)
    {
        return vrijeme::formatirajDatum(termin.getDatum()) + " " +
               formatirajSatIMinut(termin.getVrijemePocetka()) + "-" +
               formatirajSatIMinut(termin.getVrijemeKraja());
    }

    std::optional<Clan> pronadjiClanaPoKorisnickomImenu(
        const std::string& korisnickoIme,
        const std::filesystem::path& putanjaClanovi)
    {
        for (const Clan& clan : UpravljanjeClanovima::ucitajClanove(putanjaClanovi))
        {
            if (clan.getKorisnickoIme() == korisnickoIme)
            {
                return clan;
            }
        }
        return std::nullopt;
    }

    std::string opisClana(int clanId, const std::unordered_map<int, Clan>& mapaClanova)
    {
        auto it = mapaClanova.find(clanId);
        if (it != mapaClanova.end())
        {
            return it->second.getIme() + " " + it->second.getPrezime() +
                   " (" + it->second.getBrojKartice() + ")";
        }
        return "Član ID " + std::to_string(clanId);
    }

    std::string opisClanaIzFajla(int clanId, const std::filesystem::path& putanjaClanovi)
    {
        for (const Clan& clan : UpravljanjeClanovima::ucitajClanove(putanjaClanovi))
        {
            if (clan.getId() == clanId)
            {
                return clan.getIme() + " " + clan.getPrezime() +
                       " (" + clan.getBrojKartice() + ")";
            }
        }
        return "Član ID " + std::to_string(clanId);
    }

    std::unordered_map<std::string, std::string> napraviMapuTrenera(
        const std::filesystem::path& putanjaZaposleni)
    {
        std::unordered_map<std::string, std::string> treneri;
        for (const Zaposleni& z : UpravljanjeZaposlenima::ucitajZaposlene(putanjaZaposleni))
        {
            std::string punoIme = z.getIme() + " " + z.getPrezime();
            if (!z.getIme().empty() || !z.getPrezime().empty())
            {
                treneri[z.getKorisnickoIme()] = punoIme + " (" + z.getKorisnickoIme() + ")";
            }
            else
            {
                treneri[z.getKorisnickoIme()] = z.getKorisnickoIme();
            }
        }
        return treneri;
    }

    std::unordered_map<int, TerminDostupnosti> napraviMapuTermina(
        const std::filesystem::path& putanjaTermini)
    {
        std::unordered_map<int, TerminDostupnosti> mapa;
        for (const TerminDostupnosti& termin : UpravljanjeDostupnoscu::ucitajTermine(putanjaTermini))
        {
            mapa.emplace(termin.getId(), termin);
        }
        return mapa;
    }

    bool paketJeAktivanZaTrenera(const Clanarina& clanarina,
                                  int clanId,
                                  const std::string& trenerId,
                                  std::time_t sada)
    {
        return clanarina.getClanId() == clanId &&
               clanarina.getTip() == "personalni" &&
               clanarina.getStatus() == "aktivan" &&
               clanarina.getKorisnickoImeTrenera() == trenerId &&
               clanarina.getDatumPocetka() <= sada;
    }

    bool imaAktivanPaketSaTerminima(int clanId,
                                    const std::string& trenerId,
                                    std::time_t sada,
                                    const std::filesystem::path& putanjaClanarine)
    {
        for (const std::string& red : SkladisteFajlova::procitajRedove(putanjaClanarine))
        {
            Clanarina clanarina = Clanarina::izReda(red);
            if (paketJeAktivanZaTrenera(clanarina, clanId, trenerId, sada) &&
                clanarina.getPreostaloTermina() >= 1)
            {
                return true;
            }
        }
        return false;
    }

    bool skiniJedanTerminIzPaketa(int clanId,
                                  const std::string& trenerId,
                                  std::time_t sada,
                                  const std::filesystem::path& putanjaClanarine)
    {
        bool umanjen = false;
        SkladisteFajlova::izmijeniRedove(putanjaClanarine, [&](std::vector<std::string>& redovi)
        {
            std::optional<std::size_t> izabraniIndeks = std::nullopt;
            int najmanjiId = 0;

            for (std::size_t i = 0; i < redovi.size(); ++i)
            {
                Clanarina clanarina = Clanarina::izReda(redovi[i]);
                if (!paketJeAktivanZaTrenera(clanarina, clanId, trenerId, sada) ||
                    clanarina.getPreostaloTermina() < 1)
                {
                    continue;
                }

                if (!izabraniIndeks.has_value() || clanarina.getId() < najmanjiId)
                {
                    izabraniIndeks = i;
                    najmanjiId = clanarina.getId();
                }
            }

            if (!izabraniIndeks.has_value())
            {
                return;
            }

            Clanarina izabrana = Clanarina::izReda(redovi[*izabraniIndeks]);
            izabrana.setPreostaloTermina(izabrana.getPreostaloTermina() - 1);
            redovi[*izabraniIndeks] = izabrana.uRed();
            umanjen = true;
        });

        return umanjen;
    }

    bool vratiJedanTerminUPaket(int clanId,
                                const std::string& trenerId,
                                const std::filesystem::path& putanjaClanarine)
    {
        bool vracen = false;
        SkladisteFajlova::izmijeniRedove(putanjaClanarine, [&](std::vector<std::string>& redovi)
        {
            std::optional<std::size_t> nepopunjeniIndeks = std::nullopt;
            int nepopunjeniId = 0;
            std::optional<std::size_t> prviAktivniIndeks = std::nullopt;
            int prviAktivniId = 0;

            for (std::size_t i = 0; i < redovi.size(); ++i)
            {
                Clanarina clanarina = Clanarina::izReda(redovi[i]);
                if (clanarina.getClanId() != clanId ||
                    clanarina.getTip() != "personalni" ||
                    clanarina.getStatus() != "aktivan" ||
                    clanarina.getKorisnickoImeTrenera() != trenerId)
                {
                    continue;
                }

                if (clanarina.getPreostaloTermina() < clanarina.getKolicina())
                {
                    if (!nepopunjeniIndeks.has_value() || clanarina.getId() < nepopunjeniId)
                    {
                        nepopunjeniIndeks = i;
                        nepopunjeniId = clanarina.getId();
                    }
                }
                if (!prviAktivniIndeks.has_value() || clanarina.getId() < prviAktivniId)
                {
                    prviAktivniIndeks = i;
                    prviAktivniId = clanarina.getId();
                }
            }

            std::optional<std::size_t> ciljniIndeks =
                nepopunjeniIndeks.has_value() ? nepopunjeniIndeks : prviAktivniIndeks;
            if (!ciljniIndeks.has_value())
            {
                return;
            }

            Clanarina ciljna = Clanarina::izReda(redovi[*ciljniIndeks]);
            ciljna.setPreostaloTermina(ciljna.getPreostaloTermina() + 1);
            redovi[*ciljniIndeks] = ciljna.uRed();
            vracen = true;
        });

        return vracen;
    }

    void postaviStatusTermina(int terminId,
                              const std::string& noviStatus,
                              const std::filesystem::path& putanjaTermini)
    {
        SkladisteFajlova::izmijeniRedove(putanjaTermini, [&](std::vector<std::string>& redovi)
        {
            for (std::string& red : redovi)
            {
                TerminDostupnosti termin = TerminDostupnosti::izReda(red);
                if (termin.getId() == terminId)
                {
                    termin.setStatus(noviStatus);
                    red = termin.uRed();
                    break;
                }
            }
        });
    }

    bool potvrdiZahtjevInterno(
        int zahtjevId,
        const std::optional<std::string>& ocekivaniTrenerId,
        const std::optional<int>& ocekivaniClanId,
        const std::string& ocekivaniPocetniStatus,
        std::string& poruka,
        const std::filesystem::path& putanjaTermini,
        const std::filesystem::path& putanjaZahtjevi,
        const std::filesystem::path& putanjaClanarine,
        const std::filesystem::path& putanjaClanovi,
        const std::filesystem::path& putanjaObavjestenja,
        std::optional<std::time_t> referentnoVrijeme)
    {
        std::time_t sada = referentnoVrijeme.has_value()
            ? referentnoVrijeme.value()
            : vrijeme::trenutnoVrijeme();

        std::optional<ZahtjevPersonalnog> ciljniZahtjev = std::nullopt;
        for (const ZahtjevPersonalnog& z : UpravljanjePersonalnim::ucitajZahtjeve(putanjaZahtjevi))
        {
            if (z.getId() == zahtjevId)
            {
                ciljniZahtjev = z;
                break;
            }
        }

        if (!ciljniZahtjev.has_value())
        {
            poruka = "Greška: zahtjev sa izabranim ID-om nije pronađen.";
            return false;
        }
        if (ocekivaniTrenerId.has_value() &&
            ciljniZahtjev->getTrenerId() != ocekivaniTrenerId.value())
        {
            poruka = "Greška: nemate pristup izabranom zahtjevu.";
            return false;
        }
        if (ocekivaniClanId.has_value() &&
            ciljniZahtjev->getClanId() != ocekivaniClanId.value())
        {
            poruka = "Greška: nemate pristup izabranom zahtjevu.";
            return false;
        }
        if (ciljniZahtjev->getStatus() != ocekivaniPocetniStatus)
        {
            poruka = "Greška: izabrani zahtjev više nije u odgovarajućem statusu za potvrdu.";
            return false;
        }

        int ciljniTerminId = (ocekivaniPocetniStatus == "predlozen_novi")
            ? ciljniZahtjev->getPredlozeniTerminId()
            : ciljniZahtjev->getTerminId();
        if (ciljniTerminId <= 0)
        {
            poruka = "Greška: predloženi termin nije validan.";
            return false;
        }

        if (!imaAktivanPaketSaTerminima(
                ciljniZahtjev->getClanId(), ciljniZahtjev->getTrenerId(), sada, putanjaClanarine))
        {
            poruka = "Potvrda odbijena: član nema aktivan paket personalnih treninga kod ovog trenera ili ima 0 preostalih termina.";
            return false;
        }

        bool terminZauzet = false;
        std::optional<TerminDostupnosti> potvrdjeniTermin = std::nullopt;
        SkladisteFajlova::izmijeniRedove(putanjaTermini, [&](std::vector<std::string>& redovi)
        {
            for (std::string& red : redovi)
            {
                TerminDostupnosti termin = TerminDostupnosti::izReda(red);
                if (termin.getId() != ciljniTerminId)
                {
                    continue;
                }
                if (termin.getTrenerId() != ciljniZahtjev->getTrenerId())
                {
                    poruka = "Greška: izabrani termin ne pripada ovom treneru.";
                    return;
                }
                if (termin.getStatus() != "slobodan")
                {
                    poruka = "Potvrda odbijena: izabrani termin više nije slobodan.";
                    return;
                }
                if (termin.getVrijemePocetka() <= sada)
                {
                    poruka = "Potvrda odbijena: izabrani termin je već počeo ili prošao.";
                    return;
                }

                termin.setStatus("zauzet");
                red = termin.uRed();
                potvrdjeniTermin = termin;
                terminZauzet = true;
                return;
            }
            poruka = "Greška: termin za izabrani zahtjev nije pronađen.";
        });

        if (!terminZauzet || !potvrdjeniTermin.has_value())
        {
            return false;
        }

        if (!skiniJedanTerminIzPaketa(
                ciljniZahtjev->getClanId(), ciljniZahtjev->getTrenerId(), sada, putanjaClanarine))
        {
            postaviStatusTermina(ciljniTerminId, "slobodan", putanjaTermini);
            poruka = "Potvrda odbijena: član nema dovoljno preostalih termina u aktivnom paketu.";
            return false;
        }

        bool zahtjevAzuriran = false;
        std::vector<int> odbijeniClanIds;
        SkladisteFajlova::izmijeniRedove(putanjaZahtjevi, [&](std::vector<std::string>& redovi)
        {
            for (const std::string& red : redovi)
            {
                ZahtjevPersonalnog z = ZahtjevPersonalnog::izReda(red);
                if (z.getId() == zahtjevId && z.getStatus() == ocekivaniPocetniStatus)
                {
                    zahtjevAzuriran = true;
                    break;
                }
            }
            if (!zahtjevAzuriran)
            {
                return;
            }

            for (std::string& red : redovi)
            {
                ZahtjevPersonalnog z = ZahtjevPersonalnog::izReda(red);
                if (z.getId() == zahtjevId)
                {
                    if (ocekivaniPocetniStatus == "predlozen_novi")
                    {
                        z.setTerminId(ciljniTerminId);
                        z.setPredlozeniTerminId(0);
                    }
                    z.setStatus("potvrdjen");
                    red = z.uRed();
                }
                else if ((z.getStatus() == "na_cekanju" && z.getTerminId() == ciljniTerminId) ||
                         (z.getStatus() == "predlozen_novi" && z.getPredlozeniTerminId() == ciljniTerminId))
                {
                    z.setStatus("odbijen");
                    z.setPorukaTrenera("Izabrani termin je u međuvremenu zauzet.");
                    red = z.uRed();
                    odbijeniClanIds.push_back(z.getClanId());
                }
            }
        });

        if (!zahtjevAzuriran)
        {
            vratiJedanTerminUPaket(
                ciljniZahtjev->getClanId(), ciljniZahtjev->getTrenerId(), putanjaClanarine);
            postaviStatusTermina(ciljniTerminId, "slobodan", putanjaTermini);
            poruka = "Greška: zahtjev je u međuvremenu promijenjen.";
            return false;
        }

        std::string tekstTermina = formatirajTerminTekst(*potvrdjeniTermin);

        Obavjestenje::posaljiObavjestenje(
            std::to_string(ciljniZahtjev->getClanId()),
            "clan",
            "Potvrđen vam je personalni trening kod trenera " + ciljniZahtjev->getTrenerId() +
                " u terminu " + tekstTermina + ".",
            sada,
            putanjaObavjestenja);

        if (ocekivaniPocetniStatus == "predlozen_novi")
        {
            std::string clanOpis = opisClanaIzFajla(ciljniZahtjev->getClanId(), putanjaClanovi);
            Obavjestenje::posaljiObavjestenje(
                ciljniZahtjev->getTrenerId(),
                "trener",
                clanOpis + " je prihvatio vaš prijedlog novog termina (" + tekstTermina +
                    ", zahtjev #" + std::to_string(zahtjevId) + ").",
                sada,
                putanjaObavjestenja);
        }

        for (int odbijeniClanId : odbijeniClanIds)
        {
            Obavjestenje::posaljiObavjestenje(
                std::to_string(odbijeniClanId),
                "clan",
                "Vaš zahtjev za personalni trening kod trenera " + ciljniZahtjev->getTrenerId() +
                    " u terminu " + tekstTermina + " je automatski odbijen jer je termin zauzet.",
                sada,
                putanjaObavjestenja);
        }

        poruka = "Personalni trening u terminu " + tekstTermina + " je potvrđen (zahtjev #" +
                 std::to_string(zahtjevId) + ").";
        if (!odbijeniClanIds.empty())
        {
            poruka += " Automatski odbijenih drugih zahtjeva za isti termin: " +
                      std::to_string(odbijeniClanIds.size()) + ".";
        }
        return true;
    }

    std::string nazivStatusaZahtjeva(const std::string& status)
    {
        if (status == "na_cekanju")
        {
            return "Na čekanju";
        }
        if (status == "predlozen_novi")
        {
            return "Predložen novi termin";
        }
        if (status == "potvrdjen")
        {
            return "Potvrđen";
        }
        if (status == "odbijen")
        {
            return "Odbijen";
        }
        if (status == "otkazan")
        {
            return "Otkazan";
        }
        if (status == "povucen")
        {
            return "Povučen";
        }
        return status;
    }
}

std::vector<ZahtjevPersonalnog> UpravljanjePersonalnim::ucitajZahtjeve(
    const std::filesystem::path& putanjaZahtjevi)
{
    std::vector<std::string> redovi = SkladisteFajlova::procitajRedove(putanjaZahtjevi);
    std::vector<ZahtjevPersonalnog> zahtjevi;
    zahtjevi.reserve(redovi.size());

    for (const std::string& red : redovi)
    {
        zahtjevi.push_back(ZahtjevPersonalnog::izReda(red));
    }

    return zahtjevi;
}

bool UpravljanjePersonalnim::posaljiZahtjev(
    int clanId,
    int terminId,
    std::string& poruka,
    const std::filesystem::path& putanjaTermini,
    const std::filesystem::path& putanjaZahtjevi,
    const std::filesystem::path& putanjaClanarine,
    const std::filesystem::path& putanjaClanovi,
    const std::filesystem::path& putanjaObavjestenja,
    std::optional<std::time_t> referentnoVrijeme)
{
    if (clanId <= 0 || terminId <= 0)
    {
        poruka = "Neispravan ID člana ili termina.";
        return false;
    }

    std::time_t sada = referentnoVrijeme.has_value()
        ? referentnoVrijeme.value()
        : vrijeme::trenutnoVrijeme();

    std::optional<TerminDostupnosti> ciljniTermin = std::nullopt;
    for (const TerminDostupnosti& termin : UpravljanjeDostupnoscu::ucitajTermine(putanjaTermini))
    {
        if (termin.getId() == terminId)
        {
            ciljniTermin = termin;
            break;
        }
    }

    if (!ciljniTermin.has_value())
    {
        poruka = "Greška: izabrani termin dostupnosti nije pronađen.";
        return false;
    }

    if (ciljniTermin->getStatus() != "slobodan" || ciljniTermin->getVrijemePocetka() <= sada)
    {
        poruka = "Slanje zahtjeva odbijeno: izabrani termin nije slobodan u budućnosti.";
        return false;
    }

    if (!imaAktivanPaketSaTerminima(
            clanId, ciljniTermin->getTrenerId(), sada, putanjaClanarine))
    {
        poruka = "Slanje zahtjeva odbijeno: nemate aktivan paket personalnih treninga kod trenera " +
                 ciljniTermin->getTrenerId() + " ili imate 0 preostalih termina.";
        return false;
    }

    bool dupliZahtjev = false;
    int noviId = 0;

    SkladisteFajlova::izmijeniRedove(putanjaZahtjevi, [&](std::vector<std::string>& redovi)
    {
        int najveciId = 0;
        for (const std::string& red : redovi)
        {
            ZahtjevPersonalnog z = ZahtjevPersonalnog::izReda(red);
            if (z.getId() > najveciId)
            {
                najveciId = z.getId();
            }

            if (z.getClanId() == clanId &&
                ((z.getStatus() == "na_cekanju" && z.getTerminId() == terminId) ||
                 (z.getStatus() == "predlozen_novi" && z.getPredlozeniTerminId() == terminId) ||
                 (z.getStatus() == "potvrdjen" && z.getTerminId() == terminId)))
            {
                dupliZahtjev = true;
                poruka = "Slanje zahtjeva odbijeno: već imate aktivan zahtjev ili potvrđen trening za ovaj termin.";
                return;
            }
        }

        noviId = najveciId + 1;
        ZahtjevPersonalnog noviZahtjev(
            noviId,
            clanId,
            ciljniTermin->getTrenerId(),
            terminId,
            0,
            "na_cekanju",
            "",
            sada);
        redovi.push_back(noviZahtjev.uRed());
    });

    if (dupliZahtjev)
    {
        return false;
    }

    std::string tekstTermina = formatirajTerminTekst(*ciljniTermin);
    std::string clanOpis = opisClanaIzFajla(clanId, putanjaClanovi);
    Obavjestenje::posaljiObavjestenje(
        ciljniTermin->getTrenerId(),
        "trener",
        "Novi zahtjev (#" + std::to_string(noviId) + ") za personalni trening od člana " +
            clanOpis + " za termin " + tekstTermina + ".",
        sada,
        putanjaObavjestenja);

    poruka = "Zahtjev za personalni trening (#" + std::to_string(noviId) +
             ") u terminu " + tekstTermina + " je poslat treneru " +
             ciljniTermin->getTrenerId() + ".";
    return true;
}

bool UpravljanjePersonalnim::povuciZahtjev(
    int clanId,
    int zahtjevId,
    std::string& poruka,
    const std::filesystem::path& putanjaZahtjevi)
{
    if (clanId <= 0 || zahtjevId <= 0)
    {
        poruka = "Neispravan ID člana ili zahtjeva.";
        return false;
    }

    bool povucen = false;
    SkladisteFajlova::izmijeniRedove(putanjaZahtjevi, [&](std::vector<std::string>& redovi)
    {
        for (std::string& red : redovi)
        {
            ZahtjevPersonalnog z = ZahtjevPersonalnog::izReda(red);
            if (z.getId() != zahtjevId || z.getClanId() != clanId)
            {
                continue;
            }

            if (z.getStatus() != "na_cekanju")
            {
                poruka = "Povlačenje nije moguće: zahtjev se može povući samo dok je na čekanju.";
                return;
            }

            z.setStatus("povucen");
            red = z.uRed();
            povucen = true;
            return;
        }
        poruka = "Greška: zahtjev sa izabranim ID-om nije pronađen.";
    });

    if (povucen)
    {
        poruka = "Zahtjev #" + std::to_string(zahtjevId) +
                 " je uspješno povučen bez promjene broja preostalih termina.";
        return true;
    }
    return false;
}

bool UpravljanjePersonalnim::prihvatiZahtjev(
    const std::string& trenerId,
    int zahtjevId,
    std::string& poruka,
    const std::filesystem::path& putanjaTermini,
    const std::filesystem::path& putanjaZahtjevi,
    const std::filesystem::path& putanjaClanarine,
    const std::filesystem::path& putanjaClanovi,
    const std::filesystem::path& putanjaObavjestenja,
    std::optional<std::time_t> referentnoVrijeme)
{
    if (trenerId.empty() || zahtjevId <= 0)
    {
        poruka = "Neispravan identifikator trenera ili zahtjeva.";
        return false;
    }

    return potvrdiZahtjevInterno(
        zahtjevId,
        trenerId,
        std::nullopt,
        "na_cekanju",
        poruka,
        putanjaTermini,
        putanjaZahtjevi,
        putanjaClanarine,
        putanjaClanovi,
        putanjaObavjestenja,
        referentnoVrijeme);
}

bool UpravljanjePersonalnim::odbijZahtjev(
    const std::string& trenerId,
    int zahtjevId,
    const std::string& porukaTrenera,
    std::string& poruka,
    const std::filesystem::path& putanjaTermini,
    const std::filesystem::path& putanjaZahtjevi,
    const std::filesystem::path& putanjaObavjestenja,
    std::optional<std::time_t> referentnoVrijeme)
{
    if (trenerId.empty() || zahtjevId <= 0)
    {
        poruka = "Neispravan identifikator trenera ili zahtjeva.";
        return false;
    }

    std::time_t sada = referentnoVrijeme.has_value()
        ? referentnoVrijeme.value()
        : vrijeme::trenutnoVrijeme();

    bool odbijen = false;
    int clanId = 0;
    int terminId = 0;

    SkladisteFajlova::izmijeniRedove(putanjaZahtjevi, [&](std::vector<std::string>& redovi)
    {
        for (std::string& red : redovi)
        {
            ZahtjevPersonalnog z = ZahtjevPersonalnog::izReda(red);
            if (z.getId() != zahtjevId || z.getTrenerId() != trenerId)
            {
                continue;
            }

            if (z.getStatus() != "na_cekanju")
            {
                poruka = "Greška: odbiti se može samo zahtjev koji je na čekanju.";
                return;
            }

            z.setStatus("odbijen");
            z.setPorukaTrenera(porukaTrenera);
            red = z.uRed();
            clanId = z.getClanId();
            terminId = z.getTerminId();
            odbijen = true;
            return;
        }
        poruka = "Greška: zahtjev sa izabranim ID-om nije pronađen za ovog trenera.";
    });

    if (!odbijen)
    {
        return false;
    }

    std::unordered_map<int, TerminDostupnosti> mapaTermina = napraviMapuTermina(putanjaTermini);
    auto it = mapaTermina.find(terminId);
    std::string opisTermina = (it != mapaTermina.end())
        ? formatirajTerminTekst(it->second)
        : ("termin ID " + std::to_string(terminId));

    std::string obavjestenje = "Trener " + trenerId + " je odbio vaš zahtjev (#" +
                               std::to_string(zahtjevId) + ") za personalni trening (" +
                               opisTermina + ").";
    if (!porukaTrenera.empty())
    {
        obavjestenje += " Poruka trenera: " + porukaTrenera;
    }

    Obavjestenje::posaljiObavjestenje(
        std::to_string(clanId), "clan", obavjestenje, sada, putanjaObavjestenja);

    poruka = "Zahtjev #" + std::to_string(zahtjevId) + " je odbijen i obavještenje je poslato članu.";
    return true;
}

bool UpravljanjePersonalnim::predloziDrugiTermin(
    const std::string& trenerId,
    int zahtjevId,
    int predlozeniTerminId,
    const std::string& porukaTrenera,
    std::string& poruka,
    const std::filesystem::path& putanjaTermini,
    const std::filesystem::path& putanjaZahtjevi,
    const std::filesystem::path& putanjaObavjestenja,
    std::optional<std::time_t> referentnoVrijeme)
{
    if (trenerId.empty() || zahtjevId <= 0 || predlozeniTerminId <= 0)
    {
        poruka = "Neispravan identifikator trenera, zahtjeva ili predloženog termina.";
        return false;
    }

    std::time_t sada = referentnoVrijeme.has_value()
        ? referentnoVrijeme.value()
        : vrijeme::trenutnoVrijeme();

    std::optional<TerminDostupnosti> predlozeniTermin = std::nullopt;
    for (const TerminDostupnosti& termin : UpravljanjeDostupnoscu::ucitajTermine(putanjaTermini))
    {
        if (termin.getId() == predlozeniTerminId)
        {
            predlozeniTermin = termin;
            break;
        }
    }

    if (!predlozeniTermin.has_value() || predlozeniTermin->getTrenerId() != trenerId)
    {
        poruka = "Greška: predloženi termin nije pronađen za ovog trenera.";
        return false;
    }
    if (predlozeniTermin->getStatus() != "slobodan" ||
        predlozeniTermin->getVrijemePocetka() <= sada)
    {
        poruka = "Greška: predloženi termin mora biti slobodan i u budućnosti.";
        return false;
    }

    bool azuriran = false;
    int clanId = 0;

    SkladisteFajlova::izmijeniRedove(putanjaZahtjevi, [&](std::vector<std::string>& redovi)
    {
        for (std::string& red : redovi)
        {
            ZahtjevPersonalnog z = ZahtjevPersonalnog::izReda(red);
            if (z.getId() != zahtjevId || z.getTrenerId() != trenerId)
            {
                continue;
            }

            if (z.getStatus() != "na_cekanju")
            {
                poruka = "Greška: prijedlog drugog termina je moguć samo za zahtjev na čekanju.";
                return;
            }
            if (z.getTerminId() == predlozeniTerminId)
            {
                poruka = "Greška: predloženi termin mora biti različit od prvobitno traženog termina.";
                return;
            }

            z.setPredlozeniTerminId(predlozeniTerminId);
            z.setStatus("predlozen_novi");
            z.setPorukaTrenera(porukaTrenera);
            red = z.uRed();
            clanId = z.getClanId();
            azuriran = true;
            return;
        }
        poruka = "Greška: zahtjev sa izabranim ID-om nije pronađen za ovog trenera.";
    });

    if (!azuriran)
    {
        return false;
    }

    std::string opisNovog = formatirajTerminTekst(*predlozeniTermin);
    std::string obavjestenje = "Trener " + trenerId + " je za vaš zahtjev #" +
                               std::to_string(zahtjevId) + " predložio novi termin: " +
                               opisNovog + ".";
    if (!porukaTrenera.empty())
    {
        obavjestenje += " Poruka trenera: " + porukaTrenera;
    }

    Obavjestenje::posaljiObavjestenje(
        std::to_string(clanId), "clan", obavjestenje, sada, putanjaObavjestenja);

    poruka = "Prijedlog novog termina (" + opisNovog + ") je poslat članu.";
    return true;
}

bool UpravljanjePersonalnim::prihvatiPrijedlogNovogTermina(
    int clanId,
    int zahtjevId,
    std::string& poruka,
    const std::filesystem::path& putanjaTermini,
    const std::filesystem::path& putanjaZahtjevi,
    const std::filesystem::path& putanjaClanarine,
    const std::filesystem::path& putanjaClanovi,
    const std::filesystem::path& putanjaObavjestenja,
    std::optional<std::time_t> referentnoVrijeme)
{
    if (clanId <= 0 || zahtjevId <= 0)
    {
        poruka = "Neispravan ID člana ili zahtjeva.";
        return false;
    }

    return potvrdiZahtjevInterno(
        zahtjevId,
        std::nullopt,
        clanId,
        "predlozen_novi",
        poruka,
        putanjaTermini,
        putanjaZahtjevi,
        putanjaClanarine,
        putanjaClanovi,
        putanjaObavjestenja,
        referentnoVrijeme);
}

bool UpravljanjePersonalnim::odbijPrijedlogNovogTermina(
    int clanId,
    int zahtjevId,
    std::string& poruka,
    const std::filesystem::path& putanjaTermini,
    const std::filesystem::path& putanjaZahtjevi,
    const std::filesystem::path& putanjaClanovi,
    const std::filesystem::path& putanjaObavjestenja,
    std::optional<std::time_t> referentnoVrijeme)
{
    if (clanId <= 0 || zahtjevId <= 0)
    {
        poruka = "Neispravan ID člana ili zahtjeva.";
        return false;
    }

    std::time_t sada = referentnoVrijeme.has_value()
        ? referentnoVrijeme.value()
        : vrijeme::trenutnoVrijeme();

    bool odbijen = false;
    std::string trenerId;
    int predlozeniTerminId = 0;

    SkladisteFajlova::izmijeniRedove(putanjaZahtjevi, [&](std::vector<std::string>& redovi)
    {
        for (std::string& red : redovi)
        {
            ZahtjevPersonalnog z = ZahtjevPersonalnog::izReda(red);
            if (z.getId() != zahtjevId || z.getClanId() != clanId)
            {
                continue;
            }

            if (z.getStatus() != "predlozen_novi")
            {
                poruka = "Greška: za izabrani zahtjev ne postoji aktivan prijedlog novog termina.";
                return;
            }

            trenerId = z.getTrenerId();
            predlozeniTerminId = z.getPredlozeniTerminId();
            z.setStatus("odbijen");
            red = z.uRed();
            odbijen = true;
            return;
        }
        poruka = "Greška: zahtjev sa izabranim ID-om nije pronađen.";
    });

    if (!odbijen)
    {
        return false;
    }

    std::unordered_map<int, TerminDostupnosti> mapaTermina = napraviMapuTermina(putanjaTermini);
    auto it = mapaTermina.find(predlozeniTerminId);
    std::string opisTermina = (it != mapaTermina.end())
        ? formatirajTerminTekst(it->second)
        : ("termin ID " + std::to_string(predlozeniTerminId));
    std::string clanOpis = opisClanaIzFajla(clanId, putanjaClanovi);

    Obavjestenje::posaljiObavjestenje(
        trenerId,
        "trener",
        clanOpis + " je odbio vaš prijedlog novog termina (" + opisTermina +
            ", zahtjev #" + std::to_string(zahtjevId) + ").",
        sada,
        putanjaObavjestenja);

    poruka = "Odbili ste prijedlog novog termina (" + opisTermina + ").";
    return true;
}

bool UpravljanjePersonalnim::otkaziTreningOdStraneClana(
    int clanId,
    int zahtjevId,
    std::string& poruka,
    const std::filesystem::path& putanjaTermini,
    const std::filesystem::path& putanjaZahtjevi,
    const std::filesystem::path& putanjaClanarine,
    const std::filesystem::path& putanjaClanovi,
    const std::filesystem::path& putanjaObavjestenja,
    std::optional<std::time_t> referentnoVrijeme)
{
    if (clanId <= 0 || zahtjevId <= 0)
    {
        poruka = "Neispravan ID člana ili zahtjeva.";
        return false;
    }

    std::time_t sada = referentnoVrijeme.has_value()
        ? referentnoVrijeme.value()
        : vrijeme::trenutnoVrijeme();

    std::optional<ZahtjevPersonalnog> ciljniZahtjev = std::nullopt;
    for (const ZahtjevPersonalnog& z : ucitajZahtjeve(putanjaZahtjevi))
    {
        if (z.getId() == zahtjevId && z.getClanId() == clanId)
        {
            ciljniZahtjev = z;
            break;
        }
    }

    if (!ciljniZahtjev.has_value())
    {
        poruka = "Greška: personalni trening sa izabranim ID-om zahtjeva nije pronađen.";
        return false;
    }
    if (ciljniZahtjev->getStatus() != "potvrdjen")
    {
        poruka = "Otkazivanje nije moguće: samo potvrđen personalni trening se može otkazati.";
        return false;
    }

    std::unordered_map<int, TerminDostupnosti> mapaTermina = napraviMapuTermina(putanjaTermini);
    auto itTermin = mapaTermina.find(ciljniZahtjev->getTerminId());
    if (itTermin == mapaTermina.end())
    {
        poruka = "Greška: pripadajući termin nije pronađen.";
        return false;
    }
    const TerminDostupnosti& termin = itTermin->second;

    if (termin.getVrijemePocetka() <= sada)
    {
        poruka = "Otkazivanje nije moguće: trening je već počeo ili je završen.";
        return false;
    }

    bool azuriranZahtjev = false;
    SkladisteFajlova::izmijeniRedove(putanjaZahtjevi, [&](std::vector<std::string>& redovi)
    {
        for (std::string& red : redovi)
        {
            ZahtjevPersonalnog z = ZahtjevPersonalnog::izReda(red);
            if (z.getId() == zahtjevId &&
                z.getClanId() == clanId &&
                z.getStatus() == "potvrdjen")
            {
                z.setStatus("otkazan");
                red = z.uRed();
                azuriranZahtjev = true;
                break;
            }
        }
    });

    if (!azuriranZahtjev)
    {
        poruka = "Greška: trening je u međuvremenu već otkazan ili promijenjen.";
        return false;
    }

    postaviStatusTermina(ciljniZahtjev->getTerminId(), "slobodan", putanjaTermini);

    double preostaloSekundi = std::difftime(termin.getVrijemePocetka(), sada);
    bool vracenTermin = false;
    if (preostaloSekundi >= DVADESET_CETIRI_SATA_SEKUNDI)
    {
        vracenTermin = vratiJedanTerminUPaket(
            clanId, ciljniZahtjev->getTrenerId(), putanjaClanarine);
    }

    std::string opisTermina = formatirajTerminTekst(termin);
    std::string clanOpis = opisClanaIzFajla(clanId, putanjaClanovi);
    Obavjestenje::posaljiObavjestenje(
        ciljniZahtjev->getTrenerId(),
        "trener",
        clanOpis + " je otkazao potvrđeni personalni trening (" + opisTermina +
            ", zahtjev #" + std::to_string(zahtjevId) + "). Termin je ponovo slobodan.",
        sada,
        putanjaObavjestenja);

    if (preostaloSekundi >= DVADESET_CETIRI_SATA_SEKUNDI)
    {
        poruka = "Potvrđeni personalni trening (" + opisTermina + ") je otkazan. " +
                 std::string(vracenTermin
                     ? "Termin je vraćen u vaš paket (+1)."
                     : "Termin je oslobođen u rasporedu.");
    }
    else
    {
        poruka = "Potvrđeni personalni trening (" + opisTermina + ") je otkazan. "
                 "Pošto je do početka ostalo manje od 24 sata, termin nije vraćen u paket.";
    }
    return true;
}

bool UpravljanjePersonalnim::otkaziTreningOdStraneTrenera(
    const std::string& trenerId,
    int zahtjevId,
    std::string& poruka,
    const std::filesystem::path& putanjaTermini,
    const std::filesystem::path& putanjaZahtjevi,
    const std::filesystem::path& putanjaClanarine,
    const std::filesystem::path& putanjaObavjestenja,
    std::optional<std::time_t> referentnoVrijeme)
{
    if (trenerId.empty() || zahtjevId <= 0)
    {
        poruka = "Neispravan identifikator trenera ili zahtjeva.";
        return false;
    }

    std::time_t sada = referentnoVrijeme.has_value()
        ? referentnoVrijeme.value()
        : vrijeme::trenutnoVrijeme();

    std::optional<ZahtjevPersonalnog> ciljniZahtjev = std::nullopt;
    for (const ZahtjevPersonalnog& z : ucitajZahtjeve(putanjaZahtjevi))
    {
        if (z.getId() == zahtjevId && z.getTrenerId() == trenerId)
        {
            ciljniZahtjev = z;
            break;
        }
    }

    if (!ciljniZahtjev.has_value())
    {
        poruka = "Greška: personalni trening sa izabranim ID-om zahtjeva nije pronađen.";
        return false;
    }
    if (ciljniZahtjev->getStatus() != "potvrdjen")
    {
        poruka = "Otkazivanje nije moguće: samo potvrđen personalni trening se može otkazati.";
        return false;
    }

    std::unordered_map<int, TerminDostupnosti> mapaTermina = napraviMapuTermina(putanjaTermini);
    auto itTermin = mapaTermina.find(ciljniZahtjev->getTerminId());
    if (itTermin == mapaTermina.end())
    {
        poruka = "Greška: pripadajući termin nije pronađen.";
        return false;
    }
    const TerminDostupnosti& termin = itTermin->second;

    if (termin.getVrijemePocetka() <= sada)
    {
        poruka = "Otkazivanje nije moguće: trening je već počeo ili je završen.";
        return false;
    }

    bool azuriranZahtjev = false;
    SkladisteFajlova::izmijeniRedove(putanjaZahtjevi, [&](std::vector<std::string>& redovi)
    {
        for (std::string& red : redovi)
        {
            ZahtjevPersonalnog z = ZahtjevPersonalnog::izReda(red);
            if (z.getId() == zahtjevId &&
                z.getTrenerId() == trenerId &&
                z.getStatus() == "potvrdjen")
            {
                z.setStatus("otkazan");
                red = z.uRed();
                azuriranZahtjev = true;
                break;
            }
        }
    });

    if (!azuriranZahtjev)
    {
        poruka = "Greška: trening je u međuvremenu već otkazan ili promijenjen.";
        return false;
    }

    postaviStatusTermina(ciljniZahtjev->getTerminId(), "uklonjen", putanjaTermini);
    vratiJedanTerminUPaket(
        ciljniZahtjev->getClanId(), trenerId, putanjaClanarine);

    std::string opisTermina = formatirajTerminTekst(termin);
    Obavjestenje::posaljiObavjestenje(
        std::to_string(ciljniZahtjev->getClanId()),
        "clan",
        "Trener " + trenerId + " je otkazao potvrđeni personalni trening (" + opisTermina +
            "). Jedan termin je vraćen u vaš paket.",
        sada,
        putanjaObavjestenja);

    poruka = "Potvrđeni personalni trening (" + opisTermina +
             ") je otkazan, termin je uklonjen iz rasporeda, a članu je vraćen 1 termin.";
    return true;
}

std::size_t UpravljanjePersonalnim::odbijZahtjeveZaTermin(
    int terminId,
    const std::string& porukaObavjestenja,
    std::time_t sada,
    const std::filesystem::path& putanjaZahtjevi,
    const std::filesystem::path& putanjaObavjestenja)
{
    if (terminId <= 0)
    {
        return 0;
    }

    std::vector<int> odbijeniClanIds;
    SkladisteFajlova::izmijeniRedove(putanjaZahtjevi, [&](std::vector<std::string>& redovi)
    {
        for (std::string& red : redovi)
        {
            ZahtjevPersonalnog z = ZahtjevPersonalnog::izReda(red);
            if ((z.getStatus() == "na_cekanju" && z.getTerminId() == terminId) ||
                (z.getStatus() == "predlozen_novi" && z.getPredlozeniTerminId() == terminId))
            {
                z.setStatus("odbijen");
                z.setPorukaTrenera(porukaObavjestenja);
                red = z.uRed();
                odbijeniClanIds.push_back(z.getClanId());
            }
        }
    });

    for (int clanId : odbijeniClanIds)
    {
        Obavjestenje::posaljiObavjestenje(
            std::to_string(clanId),
            "clan",
            porukaObavjestenja,
            sada,
            putanjaObavjestenja);
    }

    return odbijeniClanIds.size();
}

int UpravljanjePersonalnim::otkaziBuduceTreningeDeaktiviranogTrenera(
    const std::string& trenerId,
    const std::filesystem::path& putanjaTermini,
    const std::filesystem::path& putanjaZahtjevi,
    const std::filesystem::path& putanjaClanarine,
    const std::filesystem::path& putanjaObavjestenja,
    std::optional<std::time_t> referentnoVrijeme)
{
    if (trenerId.empty())
    {
        return 0;
    }

    std::time_t sada = referentnoVrijeme.has_value()
        ? referentnoVrijeme.value()
        : vrijeme::trenutnoVrijeme();

    std::unordered_map<int, TerminDostupnosti> mapaTermina = napraviMapuTermina(putanjaTermini);

    struct OtkazaniZapis
    {
        int clanId;
        int terminId;
        std::string opisTermina;
    };

<<<<<<< HEAD
    struct OdbijeniZapis
    {
        int clanId;
        int zahtjevId;
        std::string opisTermina;
    };

    std::vector<OtkazaniZapis> otkazani;
    std::vector<OdbijeniZapis> odbijeni;
    std::set<int> terminiZaUklanjanje;

    auto opisTerminaZaId = [&](int terminId) -> std::string
    {
        auto itTermin = mapaTermina.find(terminId);
        if (itTermin != mapaTermina.end())
        {
            return formatirajTerminTekst(itTermin->second);
        }
        return "termin ID " + std::to_string(terminId);
    };

=======
    std::vector<OtkazaniZapis> otkazani;
    std::set<int> terminiZaUklanjanje;

>>>>>>> 1dee4be4c74de3f8cc230f04e27d64845ec2ca82
    SkladisteFajlova::izmijeniRedove(putanjaZahtjevi, [&](std::vector<std::string>& redovi)
    {
        for (std::string& red : redovi)
        {
            ZahtjevPersonalnog z = ZahtjevPersonalnog::izReda(red);
<<<<<<< HEAD
            if (z.getTrenerId() != trenerId)
=======
            if (z.getTrenerId() != trenerId || z.getStatus() != "potvrdjen")
>>>>>>> 1dee4be4c74de3f8cc230f04e27d64845ec2ca82
            {
                continue;
            }

<<<<<<< HEAD
            if (z.getStatus() == "potvrdjen")
            {
                auto itTermin = mapaTermina.find(z.getTerminId());
                if (itTermin == mapaTermina.end() || itTermin->second.getVrijemePocetka() <= sada)
                {
                    continue;
                }

                z.setStatus("otkazan");
                red = z.uRed();
                terminiZaUklanjanje.insert(z.getTerminId());
                otkazani.push_back({
                    z.getClanId(),
                    z.getTerminId(),
                    formatirajTerminTekst(itTermin->second)
                });
            }
            else if (z.getStatus() == "na_cekanju" || z.getStatus() == "predlozen_novi")
            {
                int referentniTerminId = (z.getStatus() == "predlozen_novi" && z.getPredlozeniTerminId() > 0)
                    ? z.getPredlozeniTerminId()
                    : z.getTerminId();

                z.setStatus("odbijen");
                z.setPorukaTrenera("Trener je deaktiviran.");
                red = z.uRed();
                odbijeni.push_back({
                    z.getClanId(),
                    z.getId(),
                    opisTerminaZaId(referentniTerminId)
                });
            }
        }
    });

    SkladisteFajlova::izmijeniRedove(putanjaTermini, [&](std::vector<std::string>& redovi)
    {
        for (std::string& red : redovi)
        {
            TerminDostupnosti termin = TerminDostupnosti::izReda(red);
            if (termin.getTrenerId() != trenerId)
            {
                continue;
            }

            bool trebaUklonitiPotvrdjeni =
                terminiZaUklanjanje.find(termin.getId()) != terminiZaUklanjanje.end();
            bool trebaUklonitiSlobodni =
                termin.getStatus() == "slobodan" && termin.getVrijemePocetka() > sada;

            if (trebaUklonitiPotvrdjeni || trebaUklonitiSlobodni)
            {
                termin.setStatus("uklonjen");
                red = termin.uRed();
            }
        }
    });
=======
            auto itTermin = mapaTermina.find(z.getTerminId());
            if (itTermin == mapaTermina.end() || itTermin->second.getVrijemePocetka() <= sada)
            {
                continue;
            }

            z.setStatus("otkazan");
            red = z.uRed();
            terminiZaUklanjanje.insert(z.getTerminId());
            otkazani.push_back({
                z.getClanId(),
                z.getTerminId(),
                formatirajTerminTekst(itTermin->second)
            });
        }
    });

    if (!terminiZaUklanjanje.empty())
    {
        SkladisteFajlova::izmijeniRedove(putanjaTermini, [&](std::vector<std::string>& redovi)
        {
            for (std::string& red : redovi)
            {
                TerminDostupnosti termin = TerminDostupnosti::izReda(red);
                if (terminiZaUklanjanje.find(termin.getId()) != terminiZaUklanjanje.end())
                {
                    termin.setStatus("uklonjen");
                    red = termin.uRed();
                }
            }
        });
    }
>>>>>>> 1dee4be4c74de3f8cc230f04e27d64845ec2ca82

    for (const OtkazaniZapis& zapis : otkazani)
    {
        vratiJedanTerminUPaket(zapis.clanId, trenerId, putanjaClanarine);
        Obavjestenje::posaljiObavjestenje(
            std::to_string(zapis.clanId),
            "clan",
            "Vaš potvrđeni personalni trening kod trenera " + trenerId + " (" +
                zapis.opisTermina + ") je otkazan jer je trener deaktiviran. "
                "Jedan termin je vraćen u vaš paket.",
            sada,
            putanjaObavjestenja);
    }

<<<<<<< HEAD
    for (const OdbijeniZapis& zapis : odbijeni)
    {
        Obavjestenje::posaljiObavjestenje(
            std::to_string(zapis.clanId),
            "clan",
            "Vaš zahtjev #" + std::to_string(zapis.zahtjevId) +
                " za personalni trening kod trenera " + trenerId + " (" +
                zapis.opisTermina + ") je odbijen jer je trener deaktiviran.",
            sada,
            putanjaObavjestenja);
    }

=======
>>>>>>> 1dee4be4c74de3f8cc230f04e27d64845ec2ca82
    return static_cast<int>(otkazani.size());
}

bool UpravljanjePersonalnim::imaPotvrdjenTreningDanas(
    int clanId,
    std::time_t sada,
    const std::filesystem::path& putanjaZahtjevi,
    const std::filesystem::path& putanjaTermini)
{
    if (clanId <= 0)
    {
        return false;
    }

    std::unordered_map<int, TerminDostupnosti> mapaTermina = napraviMapuTermina(putanjaTermini);
    for (const ZahtjevPersonalnog& z : ucitajZahtjeve(putanjaZahtjevi))
    {
        if (z.getClanId() != clanId || z.getStatus() != "potvrdjen")
        {
            continue;
        }

        auto it = mapaTermina.find(z.getTerminId());
        if (it != mapaTermina.end() &&
            it->second.getStatus() == "zauzet" &&
            vrijeme::istiDan(it->second.getDatum(), sada))
        {
            return true;
        }
    }

    return false;
}

void UpravljanjePersonalnim::prikaziMeniClana(
    const KorisnickiNalog& prijavljeniNalog,
    const std::filesystem::path& putanjaClanovi,
    const std::filesystem::path& putanjaTermini,
    const std::filesystem::path& putanjaZahtjevi,
    const std::filesystem::path& putanjaClanarine,
    const std::filesystem::path& putanjaZaposleni,
    const std::filesystem::path& putanjaObavjestenja)
{
    std::optional<Clan> clan = pronadjiClanaPoKorisnickomImenu(
        prijavljeniNalog.getKorisnickoIme(), putanjaClanovi);
    if (!clan.has_value())
    {
        std::cout << "Greška: podaci člana nisu pronađeni u evidenciji.\n";
        unos::pauziraj();
        unos::ocistiEkran();
        return;
    }

    while (true)
    {
        std::time_t sada = vrijeme::trenutnoVrijeme();
        std::unordered_map<std::string, std::string> imenaTrenera =
            napraviMapuTrenera(putanjaZaposleni);
        std::unordered_map<int, TerminDostupnosti> mapaTermina =
            napraviMapuTermina(putanjaTermini);

        std::vector<Clanarina> aktivniPaketi;
        std::set<std::string> treneriSaAktivnimPaketom;
        for (const std::string& red : SkladisteFajlova::procitajRedove(putanjaClanarine))
        {
            Clanarina c = Clanarina::izReda(red);
            if (c.getClanId() == clan->getId() &&
                c.getTip() == "personalni" &&
                c.getStatus() == "aktivan" &&
                c.getDatumPocetka() <= sada)
            {
                aktivniPaketi.push_back(c);
                if (c.getPreostaloTermina() >= 1)
                {
                    treneriSaAktivnimPaketom.insert(c.getKorisnickoImeTrenera());
                }
            }
        }

        std::cout << "=== Moji paketi personalnih treninga ===\n";
        if (aktivniPaketi.empty())
        {
            std::cout << "Nemate aktivan paket personalnih treninga.\n";
        }
        else
        {
            for (const Clanarina& paket : aktivniPaketi)
            {
                auto itTrener = imenaTrenera.find(paket.getKorisnickoImeTrenera());
                std::string opisTrenera = (itTrener != imenaTrenera.end())
                    ? itTrener->second
                    : paket.getKorisnickoImeTrenera();
                std::cout << "- " << paket.getNazivPaketa()
                          << " | Trener: " << opisTrenera
                          << " | Preostalo termina: " << paket.getPreostaloTermina() << "\n";
            }
        }

        std::vector<ZahtjevPersonalnog> mojiZahtjevi;
        for (const ZahtjevPersonalnog& z : ucitajZahtjeve(putanjaZahtjevi))
        {
            if (z.getClanId() == clan->getId())
            {
                mojiZahtjevi.push_back(z);
            }
        }

        std::cout << "\n=== Moji zahtjevi i potvrđeni personalni treninzi ===\n";
        if (mojiZahtjevi.empty())
        {
            std::cout << "Nemate evidencije zahtjeva za personalne treninge.\n";
        }
        else
        {
            for (const ZahtjevPersonalnog& z : mojiZahtjevi)
            {
                auto itTrener = imenaTrenera.find(z.getTrenerId());
                std::string opisTrenera = (itTrener != imenaTrenera.end())
                    ? itTrener->second
                    : z.getTrenerId();
                auto itTermin = mapaTermina.find(z.getTerminId());
                std::string opisTermina = (itTermin != mapaTermina.end())
                    ? formatirajTerminTekst(itTermin->second)
                    : ("Termin ID " + std::to_string(z.getTerminId()));

                std::cout << "[Zahtjev #" << z.getId() << "] "
                          << nazivStatusaZahtjeva(z.getStatus())
                          << " | Trener: " << opisTrenera
                          << " | Termin: " << opisTermina;

                if (z.getPredlozeniTerminId() > 0)
                {
                    auto itPredlozeni = mapaTermina.find(z.getPredlozeniTerminId());
                    std::string opisPredlozenog = (itPredlozeni != mapaTermina.end())
                        ? formatirajTerminTekst(itPredlozeni->second)
                        : ("Termin ID " + std::to_string(z.getPredlozeniTerminId()));
                    std::cout << " | Predloženi novi: " << opisPredlozenog;
                }
                if (!z.getPorukaTrenera().empty())
                {
                    std::cout << " | Poruka: " << z.getPorukaTrenera();
                }
                std::cout << "\n";
            }
        }

        int izbor = unos::prikaziMeni(
            "Personalni treninzi",
            {
                "Pregled slobodnih termina i slanje zahtjeva",
                "Povlačenje zahtjeva na čekanju",
                "Odgovor na prijedlog novog termina",
                "Otkazivanje potvrđenog personalnog treninga"
            },
            "Povratak");

        if (izbor == 0)
        {
            break;
        }

        dogadjaji::obradiVremenskeDogadjaje();
        sada = vrijeme::trenutnoVrijeme();

        if (izbor == 1)
        {
            std::vector<TerminDostupnosti> dostupniTermini;
            for (const TerminDostupnosti& termin : UpravljanjeDostupnoscu::ucitajTermine(putanjaTermini))
            {
                if (termin.getStatus() == "slobodan" &&
                    termin.getVrijemePocetka() > sada &&
                    treneriSaAktivnimPaketom.find(termin.getTrenerId()) !=
                        treneriSaAktivnimPaketom.end())
                {
                    dostupniTermini.push_back(termin);
                }
            }

            std::sort(dostupniTermini.begin(),
                      dostupniTermini.end(),
                      [](const TerminDostupnosti& a, const TerminDostupnosti& b)
                      {
                          if (a.getVrijemePocetka() != b.getVrijemePocetka())
                          {
                              return a.getVrijemePocetka() < b.getVrijemePocetka();
                          }
                          return a.getId() < b.getId();
                      });

            std::cout << "=== Slobodni termini trenera kod kojih imate aktivan paket ===\n";
            if (dostupniTermini.empty())
            {
                std::cout << "Trenutno nema dostupnih slobodnih termina ili nemate aktivan paket sa preostalim terminima.\n";
            }
            else
            {
                for (const TerminDostupnosti& t : dostupniTermini)
                {
                    auto itTrener = imenaTrenera.find(t.getTrenerId());
                    std::string opisTrenera = (itTrener != imenaTrenera.end())
                        ? itTrener->second
                        : t.getTrenerId();
                    std::cout << "[Termin ID: " << t.getId() << "] "
                              << formatirajTerminTekst(t)
                              << " | Trener: " << opisTrenera << "\n";
                }

                int terminId = unos::unesiCijeliBroj(
                    "\nUnesite ID termina za slanje zahtjeva (0 za povratak): ",
                    0,
                    1000000);
                if (terminId == 0)
                {
                    unos::ocistiEkran();
                    continue;
                }

                std::string poruka;
                posaljiZahtjev(
                    clan->getId(),
                    terminId,
                    poruka,
                    putanjaTermini,
                    putanjaZahtjevi,
                    putanjaClanarine,
                    putanjaClanovi,
                    putanjaObavjestenja);
                std::cout << poruka << "\n";
            }
        }
        else if (izbor == 2)
        {
            int zahtjevId = unos::unesiCijeliBroj(
                "Unesite ID zahtjeva za povlačenje (0 za povratak): ",
                0,
                1000000);
            if (zahtjevId == 0)
            {
                unos::ocistiEkran();
                continue;
            }

            std::string poruka;
            povuciZahtjev(clan->getId(), zahtjevId, poruka, putanjaZahtjevi);
            std::cout << poruka << "\n";
        }
        else if (izbor == 3)
        {
            int zahtjevId = unos::unesiCijeliBroj(
                "Unesite ID zahtjeva sa prijedlogom novog termina (0 za povratak): ",
                0,
                1000000);
            if (zahtjevId == 0)
            {
                unos::ocistiEkran();
                continue;
            }

            int akcija = unos::prikaziMeni(
                "Odgovor na prijedlog novog termina (zahtjev #" + std::to_string(zahtjevId) + ")",
                {"Prihvati predloženi termin", "Odbij predloženi termin"},
                "Odustani");
            if (akcija == 1)
            {
                std::string poruka;
                prihvatiPrijedlogNovogTermina(
                    clan->getId(),
                    zahtjevId,
                    poruka,
                    putanjaTermini,
                    putanjaZahtjevi,
                    putanjaClanarine,
                    putanjaClanovi,
                    putanjaObavjestenja);
                std::cout << poruka << "\n";
            }
            else if (akcija == 2)
            {
                std::string poruka;
                odbijPrijedlogNovogTermina(
                    clan->getId(),
                    zahtjevId,
                    poruka,
                    putanjaTermini,
                    putanjaZahtjevi,
                    putanjaClanovi,
                    putanjaObavjestenja);
                std::cout << poruka << "\n";
            }
            else
            {
                std::cout << "Akcija je otkazana.\n";
            }
        }
        else if (izbor == 4)
        {
            int zahtjevId = unos::unesiCijeliBroj(
                "Unesite ID potvrđenog zahtjeva za otkazivanje (0 za povratak): ",
                0,
                1000000);
            if (zahtjevId == 0)
            {
                unos::ocistiEkran();
                continue;
            }

            int potvrda = unos::prikaziMeni(
                "Potvrda otkazivanja treninga (zahtjev #" + std::to_string(zahtjevId) + ")",
                {"Potvrdi otkazivanje"},
                "Odustani");
            if (potvrda == 1)
            {
                std::string poruka;
                otkaziTreningOdStraneClana(
                    clan->getId(),
                    zahtjevId,
                    poruka,
                    putanjaTermini,
                    putanjaZahtjevi,
                    putanjaClanarine,
                    putanjaClanovi,
                    putanjaObavjestenja);
                std::cout << poruka << "\n";
            }
            else
            {
                std::cout << "Otkazivanje je prekinuto.\n";
            }
        }

        unos::pauziraj();
        unos::ocistiEkran();
    }
}

void UpravljanjePersonalnim::prikaziMeniTrenera(
    const KorisnickiNalog& prijavljeniNalog,
    const std::filesystem::path& putanjaClanovi,
    const std::filesystem::path& putanjaTermini,
    const std::filesystem::path& putanjaZahtjevi,
    const std::filesystem::path& putanjaClanarine,
    const std::filesystem::path& putanjaObavjestenja)
{
    const std::string& trenerId = prijavljeniNalog.getKorisnickoIme();

    while (true)
    {
        std::time_t sada = vrijeme::trenutnoVrijeme();
        std::unordered_map<int, Clan> mapaClanova;
        for (const Clan& c : UpravljanjeClanovima::ucitajClanove(putanjaClanovi))
        {
            mapaClanova.emplace(c.getId(), c);
        }
        std::unordered_map<int, TerminDostupnosti> mapaTermina =
            napraviMapuTermina(putanjaTermini);

        std::vector<ZahtjevPersonalnog> naCekanju;
        std::vector<ZahtjevPersonalnog> predlozeni;
        std::vector<ZahtjevPersonalnog> potvrdjeni;

        for (const ZahtjevPersonalnog& z : ucitajZahtjeve(putanjaZahtjevi))
        {
            if (z.getTrenerId() != trenerId)
            {
                continue;
            }
            if (z.getStatus() == "na_cekanju")
            {
                naCekanju.push_back(z);
            }
            else if (z.getStatus() == "predlozen_novi")
            {
                predlozeni.push_back(z);
            }
            else if (z.getStatus() == "potvrdjen")
            {
                auto itTermin = mapaTermina.find(z.getTerminId());
                if (itTermin != mapaTermina.end() && itTermin->second.getVrijemePocetka() > sada)
                {
                    potvrdjeni.push_back(z);
                }
            }
        }

        auto ispisiListuZahtjeva = [&](const std::string& naslov,
                                       const std::vector<ZahtjevPersonalnog>& lista,
                                       const std::string& praznaPoruka)
        {
            std::cout << naslov << "\n";
            if (lista.empty())
            {
                std::cout << praznaPoruka << "\n";
                return;
            }
            for (const ZahtjevPersonalnog& z : lista)
            {
                auto itTermin = mapaTermina.find(z.getTerminId());
                std::string opisTermina = (itTermin != mapaTermina.end())
                    ? formatirajTerminTekst(itTermin->second)
                    : ("Termin ID " + std::to_string(z.getTerminId()));

                std::cout << "[Zahtjev #" << z.getId() << "] Član: "
                          << opisClana(z.getClanId(), mapaClanova)
                          << " | Termin: " << opisTermina;

                if (z.getPredlozeniTerminId() > 0)
                {
                    auto itPredlozeni = mapaTermina.find(z.getPredlozeniTerminId());
                    std::string opisPredlozenog = (itPredlozeni != mapaTermina.end())
                        ? formatirajTerminTekst(itPredlozeni->second)
                        : ("Termin ID " + std::to_string(z.getPredlozeniTerminId()));
                    std::cout << " | Predloženi: " << opisPredlozenog;
                }
                std::cout << "\n";
            }
        };

        ispisiListuZahtjeva(
            "=== Zahtjevi na čekanju ===",
            naCekanju,
            "Nema pristiglih zahtjeva na čekanju.");
        std::cout << "\n";
        ispisiListuZahtjeva(
            "=== Zahtjevi sa predloženim novim terminom ===",
            predlozeni,
            "Nema zahtjeva koji čekaju odgovor člana na prijedlog.");
        std::cout << "\n";
        ispisiListuZahtjeva(
            "=== Potvrđeni budući personalni treninzi ===",
            potvrdjeni,
            "Nemate potvrđenih budućih personalnih treninga.");

        int izbor = unos::prikaziMeni(
            "Zahtjevi za personalne treninge",
            {
                "Prihvati zahtjev",
                "Odbij zahtjev",
                "Predloži drugi termin",
                "Otkaži potvrđeni personalni trening"
            },
            "Nazad");

        if (izbor == 0)
        {
            break;
        }

        dogadjaji::obradiVremenskeDogadjaje();
        sada = vrijeme::trenutnoVrijeme();

        if (izbor == 1)
        {
            int zahtjevId = unos::unesiCijeliBroj(
                "Unesite ID zahtjeva za prihvatanje (0 za povratak): ",
                0,
                1000000);
            if (zahtjevId == 0)
            {
                unos::ocistiEkran();
                continue;
            }

            std::string poruka;
            prihvatiZahtjev(
                trenerId,
                zahtjevId,
                poruka,
                putanjaTermini,
                putanjaZahtjevi,
                putanjaClanarine,
                putanjaClanovi,
                putanjaObavjestenja);
            std::cout << poruka << "\n";
        }
        else if (izbor == 2)
        {
            int zahtjevId = unos::unesiCijeliBroj(
                "Unesite ID zahtjeva za odbijanje (0 za povratak): ",
                0,
                1000000);
            if (zahtjevId == 0)
            {
                unos::ocistiEkran();
                continue;
            }

            std::string porukaTrenera = unos::unesiOpcioniTekst(
                "Opciona poruka članu (Enter za preskakanje): ");

            std::string poruka;
            odbijZahtjev(
                trenerId,
                zahtjevId,
                porukaTrenera,
                poruka,
                putanjaTermini,
                putanjaZahtjevi,
                putanjaObavjestenja);
            std::cout << poruka << "\n";
        }
        else if (izbor == 3)
        {
            int zahtjevId = unos::unesiCijeliBroj(
                "Unesite ID zahtjeva za prijedlog drugog termina (0 za povratak): ",
                0,
                1000000);
            if (zahtjevId == 0)
            {
                unos::ocistiEkran();
                continue;
            }

            std::vector<TerminDostupnosti> slobodni;
            for (const TerminDostupnosti& t : UpravljanjeDostupnoscu::ucitajTermine(putanjaTermini))
            {
                if (t.getTrenerId() == trenerId &&
                    t.getStatus() == "slobodan" &&
                    t.getVrijemePocetka() > sada)
                {
                    slobodni.push_back(t);
                }
            }

            if (slobodni.empty())
            {
                std::cout << "Nemate budućih slobodnih termina za prijedlog.\n";
            }
            else
            {
                std::cout << "\n--- Vaši slobodni termini ---\n";
                for (const TerminDostupnosti& t : slobodni)
                {
                    std::cout << "[Termin ID: " << t.getId() << "] "
                              << formatirajTerminTekst(t) << "\n";
                }

                int noviTerminId = unos::unesiCijeliBroj(
                    "Unesite ID predloženog termina (0 za povratak): ",
                    0,
                    1000000);
                if (noviTerminId == 0)
                {
                    unos::ocistiEkran();
                    continue;
                }

                std::string porukaTrenera = unos::unesiOpcioniTekst(
                    "Opciona poruka članu (Enter za preskakanje): ");

                std::string poruka;
                predloziDrugiTermin(
                    trenerId,
                    zahtjevId,
                    noviTerminId,
                    porukaTrenera,
                    poruka,
                    putanjaTermini,
                    putanjaZahtjevi,
                    putanjaObavjestenja);
                std::cout << poruka << "\n";
            }
        }
        else if (izbor == 4)
        {
            int zahtjevId = unos::unesiCijeliBroj(
                "Unesite ID potvrđenog zahtjeva za otkazivanje (0 za povratak): ",
                0,
                1000000);
            if (zahtjevId == 0)
            {
                unos::ocistiEkran();
                continue;
            }

            int potvrda = unos::prikaziMeni(
                "Potvrda otkazivanja treninga (zahtjev #" + std::to_string(zahtjevId) + ")",
                {"Potvrdi otkazivanje"},
                "Odustani");
            if (potvrda == 1)
            {
                std::string poruka;
                otkaziTreningOdStraneTrenera(
                    trenerId,
                    zahtjevId,
                    poruka,
                    putanjaTermini,
                    putanjaZahtjevi,
                    putanjaClanarine,
                    putanjaObavjestenja);
                std::cout << poruka << "\n";
            }
            else
            {
                std::cout << "Otkazivanje je prekinuto.\n";
            }
        }

        unos::pauziraj();
        unos::ocistiEkran();
    }
}
