#include "UpravljanjeZamjenama.h"
#include "Dogadjaji.h"
#include "Obavjestenje.h"
#include "PrijavaGrupnog.h"
#include "SkladisteFajlova.h"
#include "Unos.h"
#include "UpravljanjeGrupnimTreninzima.h"
#include "UpravljanjeNalozima.h"
#include "UpravljanjeZaposlenima.h"
#include "Vrijeme.h"

#include <algorithm>
#include <cstddef>
#include <ctime>
#include <iostream>
#include <utility>

namespace
{
    const double MIN_VRIJEME_DO_TRENINGA_SEKUNDE = 3.0 * 3600.0;

    bool jeRokZaZamjenuProsao(std::time_t pocetakTreninga, std::time_t sada)
    {
        return std::difftime(pocetakTreninga, sada) <= MIN_VRIJEME_DO_TRENINGA_SEKUNDE;
    }

    bool terminiSePreklapaju(std::time_t pocetakA,
                             unsigned int trajanjeA,
                             std::time_t pocetakB,
                             unsigned int trajanjeB)
    {
        double razlikaAB = std::difftime(pocetakB, pocetakA);
        double razlikaBA = std::difftime(pocetakA, pocetakB);
        return razlikaAB < static_cast<double>(trajanjeA) * 60.0 &&
               razlikaBA < static_cast<double>(trajanjeB) * 60.0;
    }

    bool postojiOtvorenZahtjevZaTrening(const std::vector<ZahtjevZamjene>& zahtjevi, int treningId)
    {
        for (const ZahtjevZamjene& zahtjev : zahtjevi)
        {
            if (zahtjev.getTreningId() == treningId && zahtjev.getStatus() == "otvoren")
            {
                return true;
            }
        }
        return false;
    }

    const GrupniTrening* pronadjiTreningPoId(const std::vector<GrupniTrening>& treninzi, int treningId)
    {
        for (const GrupniTrening& trening : treninzi)
        {
            if (trening.getId() == treningId)
            {
                return &trening;
            }
        }
        return nullptr;
    }

    const Zaposleni* pronadjiZaposlenog(const std::vector<Zaposleni>& zaposleni,
                                        const std::string& korisnickoIme)
    {
        for (const Zaposleni& z : zaposleni)
        {
            if (z.getKorisnickoIme() == korisnickoIme)
            {
                return &z;
            }
        }
        return nullptr;
    }

    std::string formatirajTrenera(const std::string& korisnickoIme,
                                  const std::vector<Zaposleni>& zaposleni)
    {
        const Zaposleni* z = pronadjiZaposlenog(zaposleni, korisnickoIme);
        if (z != nullptr)
        {
            return z->getIme() + " " + z->getPrezime() + " (" + z->getKorisnickoIme() + ")";
        }
        return korisnickoIme;
    }

    bool jeAktivanTrener(const std::string& korisnickoIme,
                         const std::vector<KorisnickiNalog>& nalozi)
    {
        for (const KorisnickiNalog& nalog : nalozi)
        {
            if (nalog.getKorisnickoIme() == korisnickoIme)
            {
                return nalog.getUloga() == "trener" && nalog.getStatusAktivnosti() == "aktivan";
            }
        }
        return false;
    }

    bool imaPreklapanjeSaGrupnimTreningom(const std::string& korisnickoImeTrenera,
                                          const GrupniTrening& ciljniTrening,
                                          const std::vector<GrupniTrening>& sviTreninzi)
    {
        for (const GrupniTrening& postojeci : sviTreninzi)
        {
            if (postojeci.getId() == ciljniTrening.getId())
            {
                continue;
            }
            if (postojeci.getKorisnickoImeTrenera() != korisnickoImeTrenera ||
                postojeci.getStatus() != "zakazan")
            {
                continue;
            }
            if (terminiSePreklapaju(ciljniTrening.getDatumIVrijemePocetka(),
                                    ciljniTrening.getTrajanjeMinuti(),
                                    postojeci.getDatumIVrijemePocetka(),
                                    postojeci.getTrajanjeMinuti()))
            {
                return true;
            }
        }
        return false;
    }

    bool jeTrenerSlobodanZaTrening(const std::string& korisnickoImeTrenera,
                                   const GrupniTrening& trening,
                                   const std::vector<GrupniTrening>& sviTreninzi,
                                   const std::vector<Zaposleni>& sviZaposleni,
                                   const std::vector<KorisnickiNalog>& sviNalozi)
    {
        if (korisnickoImeTrenera == trening.getKorisnickoImeTrenera())
        {
            return false;
        }

        if (!jeAktivanTrener(korisnickoImeTrenera, sviNalozi))
        {
            return false;
        }

        const Zaposleni* trener = pronadjiZaposlenog(sviZaposleni, korisnickoImeTrenera);
        if (trener == nullptr ||
            trener->getSpecijalizacija().empty() ||
            trener->getSpecijalizacija() != trening.getTipTreninga())
        {
            return false;
        }

        if (imaPreklapanjeSaGrupnimTreningom(korisnickoImeTrenera, trening, sviTreninzi))
        {
            return false;
        }

        if (UpravljanjeGrupnimTreninzima::imaPreklapanjeSaPersonalnimTreningom(
                korisnickoImeTrenera,
                trening.getDatumIVrijemePocetka(),
                trening.getTrajanjeMinuti()))
        {
            return false;
        }

        return true;
    }

    std::vector<Zaposleni> pronadjiSlobodneTrenereIzPodataka(
        const GrupniTrening& trening,
        const std::vector<GrupniTrening>& sviTreninzi,
        const std::vector<Zaposleni>& sviZaposleni,
        const std::vector<KorisnickiNalog>& sviNalozi)
    {
        std::vector<Zaposleni> slobodni;
        for (const Zaposleni& z : sviZaposleni)
        {
            if (jeTrenerSlobodanZaTrening(z.getKorisnickoIme(),
                                          trening,
                                          sviTreninzi,
                                          sviZaposleni,
                                          sviNalozi))
            {
                slobodni.push_back(z);
            }
        }
        return slobodni;
    }

    void sortirajZahtjevePoTerminu(std::vector<ZahtjevZamjene>& zahtjevi,
                                   const std::vector<GrupniTrening>& treninzi)
    {
        std::sort(zahtjevi.begin(),
                  zahtjevi.end(),
                  [&treninzi](const ZahtjevZamjene& a, const ZahtjevZamjene& b)
                  {
                      const GrupniTrening* treningA = pronadjiTreningPoId(treninzi, a.getTreningId());
                      const GrupniTrening* treningB = pronadjiTreningPoId(treninzi, b.getTreningId());
                      std::time_t vrijemeA = (treningA != nullptr)
                          ? treningA->getDatumIVrijemePocetka()
                          : a.getVrijemeKreiranja();
                      std::time_t vrijemeB = (treningB != nullptr)
                          ? treningB->getDatumIVrijemePocetka()
                          : b.getVrijemeKreiranja();

                      if (vrijemeA != vrijemeB)
                      {
                          return vrijemeA < vrijemeB;
                      }
                      return a.getId() < b.getId();
                  });
    }

    std::string formatirajZahtjevZaPrikaz(const ZahtjevZamjene& zahtjev,
                                          const GrupniTrening* trening,
                                          const std::vector<Zaposleni>& zaposleni)
    {
        std::string opis = "[Zahtjev #" + std::to_string(zahtjev.getId()) + "] ";
        if (trening != nullptr)
        {
            opis += vrijeme::formatirajVrijeme(trening->getDatumIVrijemePocetka()) +
                    " (" + std::to_string(trening->getTrajanjeMinuti()) + " min) | " +
                    trening->getTipTreninga();
        }
        else
        {
            opis += "Trening ID: " + std::to_string(zahtjev.getTreningId());
        }

        opis += " | Trener: " + formatirajTrenera(zahtjev.getOriginalniTrenerId(), zaposleni);

        if (!zahtjev.getRazlog().empty())
        {
            opis += " | Razlog: " + zahtjev.getRazlog();
        }

        return opis;
    }

    std::vector<std::string> ucitajPrijavljeneClanove(int treningId,
                                                      const std::filesystem::path& putanjaPrijave)
    {
        std::vector<std::string> clanovi;
        for (const std::string& red : SkladisteFajlova::procitajRedove(putanjaPrijave))
        {
            PrijavaGrupnog prijava = PrijavaGrupnog::izReda(red);
            if (prijava.getTreningId() == treningId && prijava.getStatus() == "prijavljen")
            {
                clanovi.push_back(std::to_string(prijava.getClanId()));
            }
        }
        return clanovi;
    }

    bool izvrsiZamjenuTrenera(int zahtjevId,
                              const std::string& noviTrenerId,
                              bool dodijelilaUprava,
                              std::string& poruka,
                              const std::filesystem::path& putanjaZahtjevi,
                              const std::filesystem::path& putanjaTreninzi,
                              const std::filesystem::path& putanjaZaposleni,
                              const std::filesystem::path& putanjaNalozi,
                              const std::filesystem::path& putanjaObavjestenja,
                              const std::filesystem::path& putanjaPrijave)
    {
        std::vector<Zaposleni> sviZaposleni = UpravljanjeZaposlenima::ucitajZaposlene(putanjaZaposleni);
        std::vector<KorisnickiNalog> sviNalozi = UpravljanjeNalozima::ucitajNaloge(putanjaNalozi);

        int treningId = 0;
        std::string originalniTrenerId;
        std::string tipTreninga;
        std::time_t pocetakTreninga = 0;
        unsigned int trajanjeMinuti = 0;
        bool treningAzuriran = false;
        bool zahtjevAzuriran = false;
        std::string greska;

        try
        {
            SkladisteFajlova::izmijeniRedove(putanjaZahtjevi, [&](std::vector<std::string>& redoviZahtjeva)
            {
                for (std::string& red : redoviZahtjeva)
                {
                    ZahtjevZamjene zahtjev = ZahtjevZamjene::izReda(red);
                    if (zahtjev.getId() != zahtjevId)
                    {
                        continue;
                    }

                    if (zahtjev.getStatus() != "otvoren")
                    {
                        greska = "Greška: zahtjev za zamjenu više nije otvoren.";
                        return;
                    }

                    if (noviTrenerId == zahtjev.getOriginalniTrenerId())
                    {
                        greska = "Greška: trener ne može preuzeti sopstveni zahtjev za zamjenu.";
                        return;
                    }

                    bool treningIzmijenjen = false;
                    SkladisteFajlova::izmijeniRedove(putanjaTreninzi, [&](std::vector<std::string>& redoviTreninga)
                    {
                        std::vector<GrupniTrening> najnovijiTreninzi;
                        najnovijiTreninzi.reserve(redoviTreninga.size());
                        for (const std::string& redTreninga : redoviTreninga)
                        {
                            najnovijiTreninzi.push_back(GrupniTrening::izReda(redTreninga));
                        }

                        std::size_t indeksCiljnog = najnovijiTreninzi.size();
                        for (std::size_t i = 0; i < najnovijiTreninzi.size(); ++i)
                        {
                            if (najnovijiTreninzi[i].getId() == zahtjev.getTreningId())
                            {
                                indeksCiljnog = i;
                                break;
                            }
                        }

                        if (indeksCiljnog == najnovijiTreninzi.size() ||
                            najnovijiTreninzi[indeksCiljnog].getStatus() != "zakazan")
                        {
                            greska = "Greška: grupni trening za ovaj zahtjev više nije aktivan.";
                            return;
                        }

                        const GrupniTrening& ciljni = najnovijiTreninzi[indeksCiljnog];
                        std::time_t sada = vrijeme::trenutnoVrijeme();
                        if (jeRokZaZamjenuProsao(ciljni.getDatumIVrijemePocetka(), sada))
                        {
                            greska = "Greška: rok za zamjenu trenera je istekao (do početka treninga je ostalo 3 sata ili manje).";
                            return;
                        }

                        if (!jeTrenerSlobodanZaTrening(noviTrenerId, ciljni, najnovijiTreninzi, sviZaposleni, sviNalozi))
                        {
                            greska = "Greška: izabrani trener nije slobodan ili nema odgovarajuću specijalizaciju za ovaj termin.";
                            return;
                        }

                        treningId = ciljni.getId();
                        originalniTrenerId = zahtjev.getOriginalniTrenerId();
                        tipTreninga = ciljni.getTipTreninga();
                        pocetakTreninga = ciljni.getDatumIVrijemePocetka();
                        trajanjeMinuti = ciljni.getTrajanjeMinuti();

                        najnovijiTreninzi[indeksCiljnog].setKorisnickoImeTrenera(noviTrenerId);
                        redoviTreninga[indeksCiljnog] = najnovijiTreninzi[indeksCiljnog].uRed();
                        treningIzmijenjen = true;
                    });

                    if (!treningIzmijenjen)
                    {
                        return;
                    }

                    treningAzuriran = true;
                    zahtjev.setNoviTrenerId(noviTrenerId);
                    zahtjev.setStatus("prihvacen");
                    red = zahtjev.uRed();
                    zahtjevAzuriran = true;
                    return;
                }

                greska = "Greška: zahtjev za zamjenu sa zadatim ID-om nije pronađen.";
            });
        }
        catch (...)
        {
            // Vracanje prvobitnog trenera ako upis fajla zahtjeva nije uspio
            if (treningAzuriran)
            {
                try
                {
                    SkladisteFajlova::izmijeniRedove(putanjaTreninzi, [&](std::vector<std::string>& redoviTreninga)
                    {
                        for (std::string& redTreninga : redoviTreninga)
                        {
                            GrupniTrening trening = GrupniTrening::izReda(redTreninga);
                            if (trening.getId() == treningId &&
                                trening.getKorisnickoImeTrenera() == noviTrenerId)
                            {
                                trening.setKorisnickoImeTrenera(originalniTrenerId);
                                redTreninga = trening.uRed();
                                return;
                            }
                        }
                    });
                }
                catch (...)
                {
                }
            }
            throw;
        }

        if (!zahtjevAzuriran)
        {
            poruka = greska;
            return false;
        }

        UpravljanjeZamjenama::ukloniSlobodanPersonalniSlotIOdbijZahtjeve(
            noviTrenerId,
            pocetakTreninga,
            trajanjeMinuti);

        std::time_t vrijemeSlanja = vrijeme::trenutnoVrijeme();
        std::string opisNovogTrenera = formatirajTrenera(noviTrenerId, sviZaposleni);
        std::string terminTekst = vrijeme::formatirajVrijeme(pocetakTreninga);

        std::string porukaOriginalnom;
        if (dodijelilaUprava)
        {
            porukaOriginalnom = "Uprava je dodijelila zamjenu za vaš grupni trening '" + tipTreninga +
                                "' (" + terminTekst + ", zahtjev #" + std::to_string(zahtjevId) +
                                "). Novi trener je " + opisNovogTrenera + ".";
        }
        else
        {
            porukaOriginalnom = "Vaš zahtjev za zamjenu (#" + std::to_string(zahtjevId) +
                                ") za grupni trening '" + tipTreninga + "' (" + terminTekst +
                                ") je prihvaćen. Trening preuzima " + opisNovogTrenera + ".";
        }
        Obavjestenje::posaljiObavjestenje(
            originalniTrenerId,
            "trener",
            porukaOriginalnom,
            vrijemeSlanja,
            putanjaObavjestenja);

        if (dodijelilaUprava)
        {
            std::string porukaNovom = "Uprava vam je dodijelila grupni trening '" + tipTreninga +
                                      "' (" + terminTekst + ") kao zamjenu (zahtjev #" +
                                      std::to_string(zahtjevId) + ").";
            Obavjestenje::posaljiObavjestenje(
                noviTrenerId,
                "trener",
                porukaNovom,
                vrijemeSlanja,
                putanjaObavjestenja);
        }

        std::vector<std::string> prijavljeniClanovi = ucitajPrijavljeneClanove(treningId, putanjaPrijave);
        std::string porukaClanu = "Promijenjen je trener za grupni trening '" + tipTreninga +
                                  "' (" + terminTekst + "). Novi trener je " + opisNovogTrenera + ".";
        for (const std::string& clanId : prijavljeniClanovi)
        {
            Obavjestenje::posaljiObavjestenje(
                clanId,
                "clan",
                porukaClanu,
                vrijemeSlanja,
                putanjaObavjestenja);
        }

        if (dodijelilaUprava)
        {
            poruka = "Trening je uspješno dodijeljen treneru " + opisNovogTrenera +
                     ". Obavještenja su poslata svim pogođenim stranama.";
        }
        else
        {
            poruka = "Uspješno ste preuzeli grupni trening '" + tipTreninga + "' (" + terminTekst +
                     "). Obavještenja su poslata prvobitnom treneru i prijavljenim članovima.";
        }
        return true;
    }
}

std::vector<ZahtjevZamjene> UpravljanjeZamjenama::ucitajZahtjeve(const std::filesystem::path& putanja)
{
    std::vector<std::string> redovi = SkladisteFajlova::procitajRedove(putanja);
    std::vector<ZahtjevZamjene> zahtjevi;
    zahtjevi.reserve(redovi.size());

    for (const std::string& red : redovi)
    {
        zahtjevi.push_back(ZahtjevZamjene::izReda(red));
    }

    return zahtjevi;
}

void UpravljanjeZamjenama::sacuvajZahtjeve(const std::vector<ZahtjevZamjene>& zahtjevi,
                                           const std::filesystem::path& putanja)
{
    std::vector<std::string> redovi;
    redovi.reserve(zahtjevi.size());

    for (const ZahtjevZamjene& zahtjev : zahtjevi)
    {
        redovi.push_back(zahtjev.uRed());
    }

    SkladisteFajlova::upisiRedove(putanja, redovi);
}

void UpravljanjeZamjenama::ukloniSlobodanPersonalniSlotIOdbijZahtjeve(
    const std::string& korisnickoImeTrenera,
    std::time_t datumIVrijemePocetka,
    unsigned int trajanjeMinuti)
{
    // TODO (M4 - Issue #20/#21): Ukloniti slobodan personalni slot trenera u ovom terminu
    // i odbiti sve zahtjeve za personalni trening na cekanju za taj slot uz slanje obavjestenja clanovima.
    (void)korisnickoImeTrenera;
    (void)datumIVrijemePocetka;
    (void)trajanjeMinuti;
}

std::vector<Zaposleni> UpravljanjeZamjenama::pronadjiSlobodneTrenere(
    const GrupniTrening& trening,
    const std::filesystem::path& putanjaTreninzi,
    const std::filesystem::path& putanjaZaposleni,
    const std::filesystem::path& putanjaNalozi)
{
    std::vector<GrupniTrening> sviTreninzi = UpravljanjeGrupnimTreninzima::ucitajTreninge(putanjaTreninzi);
    std::vector<Zaposleni> sviZaposleni = UpravljanjeZaposlenima::ucitajZaposlene(putanjaZaposleni);
    std::vector<KorisnickiNalog> sviNalozi = UpravljanjeNalozima::ucitajNaloge(putanjaNalozi);

    return pronadjiSlobodneTrenereIzPodataka(trening, sviTreninzi, sviZaposleni, sviNalozi);
}

std::vector<ZahtjevZamjene> UpravljanjeZamjenama::pronadjiDostupneZahtjeveZaTrenera(
    const std::string& korisnickoImeTrenera,
    const std::filesystem::path& putanjaZahtjevi,
    const std::filesystem::path& putanjaTreninzi,
    const std::filesystem::path& putanjaZaposleni,
    const std::filesystem::path& putanjaNalozi)
{
    std::vector<ZahtjevZamjene> sviZahtjevi = ucitajZahtjeve(putanjaZahtjevi);
    std::vector<GrupniTrening> sviTreninzi = UpravljanjeGrupnimTreninzima::ucitajTreninge(putanjaTreninzi);
    std::vector<Zaposleni> sviZaposleni = UpravljanjeZaposlenima::ucitajZaposlene(putanjaZaposleni);
    std::vector<KorisnickiNalog> sviNalozi = UpravljanjeNalozima::ucitajNaloge(putanjaNalozi);
    std::time_t sada = vrijeme::trenutnoVrijeme();

    std::vector<ZahtjevZamjene> dostupni;
    for (const ZahtjevZamjene& zahtjev : sviZahtjevi)
    {
        if (zahtjev.getStatus() != "otvoren" ||
            zahtjev.getOriginalniTrenerId() == korisnickoImeTrenera)
        {
            continue;
        }

        const GrupniTrening* trening = pronadjiTreningPoId(sviTreninzi, zahtjev.getTreningId());
        if (trening == nullptr ||
            trening->getStatus() != "zakazan" ||
            jeRokZaZamjenuProsao(trening->getDatumIVrijemePocetka(), sada))
        {
            continue;
        }

        if (jeTrenerSlobodanZaTrening(korisnickoImeTrenera,
                                      *trening,
                                      sviTreninzi,
                                      sviZaposleni,
                                      sviNalozi))
        {
            dostupni.push_back(zahtjev);
        }
    }

    sortirajZahtjevePoTerminu(dostupni, sviTreninzi);
    return dostupni;
}

std::vector<ZahtjevZamjene> UpravljanjeZamjenama::pronadjiOtvoreneZahtjeve(
    const std::filesystem::path& putanjaZahtjevi,
    const std::filesystem::path& putanjaTreninzi)
{
    std::vector<ZahtjevZamjene> sviZahtjevi = ucitajZahtjeve(putanjaZahtjevi);
    std::vector<GrupniTrening> sviTreninzi = UpravljanjeGrupnimTreninzima::ucitajTreninge(putanjaTreninzi);
    std::time_t sada = vrijeme::trenutnoVrijeme();

    std::vector<ZahtjevZamjene> otvoreni;
    for (const ZahtjevZamjene& zahtjev : sviZahtjevi)
    {
        if (zahtjev.getStatus() != "otvoren")
        {
            continue;
        }

        const GrupniTrening* trening = pronadjiTreningPoId(sviTreninzi, zahtjev.getTreningId());
        if (trening == nullptr ||
            trening->getStatus() != "zakazan" ||
            jeRokZaZamjenuProsao(trening->getDatumIVrijemePocetka(), sada))
        {
            continue;
        }

        otvoreni.push_back(zahtjev);
    }

    sortirajZahtjevePoTerminu(otvoreni, sviTreninzi);
    return otvoreni;
}

bool UpravljanjeZamjenama::posaljiZahtjev(const std::string& korisnickoImeTrenera,
                                          int treningId,
                                          const std::string& razlog,
                                          std::string& poruka,
                                          const std::filesystem::path& putanjaZahtjevi,
                                          const std::filesystem::path& putanjaTreninzi)
{
    std::vector<GrupniTrening> treninzi = UpravljanjeGrupnimTreninzima::ucitajTreninge(putanjaTreninzi);
    const GrupniTrening* izabraniTrening = pronadjiTreningPoId(treninzi, treningId);

    if (izabraniTrening == nullptr)
    {
        poruka = "Greška: grupni trening sa zadatim ID-om nije pronađen.";
        return false;
    }

    if (izabraniTrening->getKorisnickoImeTrenera() != korisnickoImeTrenera)
    {
        poruka = "Greška: možete poslati zahtjev za zamjenu samo za sopstveni grupni trening.";
        return false;
    }

    if (izabraniTrening->getStatus() != "zakazan")
    {
        poruka = "Greška: zahtjev za zamjenu je moguće poslati samo za zakazan grupni trening.";
        return false;
    }

    std::time_t sada = vrijeme::trenutnoVrijeme();
    if (jeRokZaZamjenuProsao(izabraniTrening->getDatumIVrijemePocetka(), sada))
    {
        poruka = "Slanje zahtjeva za zamjenu nije dozvoljeno ako je do početka treninga ostalo 3 sata ili manje.";
        return false;
    }

    bool vecPostoji = false;
    int noviId = 0;

    SkladisteFajlova::izmijeniRedove(putanjaZahtjevi, [&](std::vector<std::string>& redovi)
    {
        int maxId = 0;
        for (const std::string& red : redovi)
        {
            ZahtjevZamjene postojeci = ZahtjevZamjene::izReda(red);
            if (postojeci.getId() > maxId)
            {
                maxId = postojeci.getId();
            }
            if (postojeci.getTreningId() == treningId && postojeci.getStatus() == "otvoren")
            {
                vecPostoji = true;
            }
        }

        if (vecPostoji)
        {
            return;
        }

        noviId = maxId + 1;
        ZahtjevZamjene noviZahtjev(noviId, treningId, korisnickoImeTrenera, sada, razlog);
        redovi.push_back(noviZahtjev.uRed());
    });

    if (vecPostoji)
    {
        poruka = "Greška: za izabrani trening već postoji otvoren zahtjev za zamjenu.";
        return false;
    }

    poruka = "Zahtjev za zamjenu je uspješno poslat (ID zahtjeva: " + std::to_string(noviId) + ").";
    return true;
}

void UpravljanjeZamjenama::posaljiZahtjevInteraktivno(const std::string& korisnickoImeTrenera,
                                                      const std::filesystem::path& putanjaZahtjevi,
                                                      const std::filesystem::path& putanjaTreninzi)
{
    std::vector<GrupniTrening> sviTreninzi = UpravljanjeGrupnimTreninzima::ucitajTreninge(putanjaTreninzi);
    std::time_t sada = vrijeme::trenutnoVrijeme();

    std::vector<GrupniTrening> buduciTreninzi;
    for (const GrupniTrening& trening : sviTreninzi)
    {
        if (trening.getKorisnickoImeTrenera() == korisnickoImeTrenera &&
            trening.getStatus() == "zakazan" &&
            trening.getDatumIVrijemePocetka() > sada)
        {
            buduciTreninzi.push_back(trening);
        }
    }

    if (buduciTreninzi.empty())
    {
        std::cout << "Nemate budućih zakazanih grupnih treninga.\n";
        return;
    }

    std::sort(buduciTreninzi.begin(),
              buduciTreninzi.end(),
              [](const GrupniTrening& a, const GrupniTrening& b)
              {
                  if (a.getDatumIVrijemePocetka() != b.getDatumIVrijemePocetka())
                  {
                      return a.getDatumIVrijemePocetka() < b.getDatumIVrijemePocetka();
                  }
                  return a.getId() < b.getId();
              });

    std::vector<std::string> opcije;
    opcije.reserve(buduciTreninzi.size());
    for (const GrupniTrening& trening : buduciTreninzi)
    {
        opcije.push_back("[ID: " + std::to_string(trening.getId()) + "] " +
                         vrijeme::formatirajVrijeme(trening.getDatumIVrijemePocetka()) +
                         " (" + std::to_string(trening.getTrajanjeMinuti()) + " min) | " +
                         trening.getTipTreninga());
    }

    int izbor = unos::prikaziMeni("Izaberite grupni trening za zamjenu", opcije, "Odustani");
    if (izbor == 0)
    {
        return;
    }

    const GrupniTrening& izabrani = buduciTreninzi[static_cast<std::size_t>(izbor - 1)];
    if (jeRokZaZamjenuProsao(izabrani.getDatumIVrijemePocetka(), vrijeme::trenutnoVrijeme()))
    {
        std::cout << "Slanje zahtjeva za zamjenu nije dozvoljeno ako je do početka treninga ostalo 3 sata ili manje.\n";
        return;
    }

    std::vector<ZahtjevZamjene> postojeciZahtjevi = ucitajZahtjeve(putanjaZahtjevi);
    if (postojiOtvorenZahtjevZaTrening(postojeciZahtjevi, izabrani.getId()))
    {
        std::cout << "Greška: za izabrani trening već postoji otvoren zahtjev za zamjenu.\n";
        return;
    }

    std::string razlog = unos::unesiOpcioniTekst("Razlog zamjene (opcionalno, Enter za preskakanje): ");

    std::string poruka;
    posaljiZahtjev(korisnickoImeTrenera,
                   izabrani.getId(),
                   razlog,
                   poruka,
                   putanjaZahtjevi,
                   putanjaTreninzi);
    std::cout << poruka << "\n";
}

bool UpravljanjeZamjenama::povuciZahtjev(const std::string& korisnickoImeTrenera,
                                         int zahtjevId,
                                         std::string& poruka,
                                         const std::filesystem::path& putanjaZahtjevi)
{
    bool pronadjen = false;
    bool nijeSopstveni = false;
    bool nijeOtvoren = false;

    SkladisteFajlova::izmijeniRedove(putanjaZahtjevi, [&](std::vector<std::string>& redovi)
    {
        for (std::string& red : redovi)
        {
            ZahtjevZamjene zahtjev = ZahtjevZamjene::izReda(red);
            if (zahtjev.getId() != zahtjevId)
            {
                continue;
            }

            pronadjen = true;
            if (zahtjev.getOriginalniTrenerId() != korisnickoImeTrenera)
            {
                nijeSopstveni = true;
                return;
            }

            if (zahtjev.getStatus() != "otvoren")
            {
                nijeOtvoren = true;
                return;
            }

            zahtjev.setStatus("povucen");
            red = zahtjev.uRed();
            return;
        }
    });

    if (!pronadjen)
    {
        poruka = "Greška: zahtjev za zamjenu sa zadatim ID-om nije pronađen.";
        return false;
    }

    if (nijeSopstveni)
    {
        poruka = "Greška: možete povući samo sopstveni zahtjev za zamjenu.";
        return false;
    }

    if (nijeOtvoren)
    {
        poruka = "Greška: zahtjev za zamjenu više nije otvoren i ne može se povući.";
        return false;
    }

    poruka = "Zahtjev za zamjenu je uspješno povučen. Trening ostaje dodijeljen vama.";
    return true;
}

void UpravljanjeZamjenama::povuciZahtjevInteraktivno(const std::string& korisnickoImeTrenera,
                                                     const std::filesystem::path& putanjaZahtjevi,
                                                     const std::filesystem::path& putanjaTreninzi)
{
    std::vector<ZahtjevZamjene> sviZahtjevi = ucitajZahtjeve(putanjaZahtjevi);
    std::vector<ZahtjevZamjene> mojiOtvoreni;
    for (const ZahtjevZamjene& zahtjev : sviZahtjevi)
    {
        if (zahtjev.getOriginalniTrenerId() == korisnickoImeTrenera &&
            zahtjev.getStatus() == "otvoren")
        {
            mojiOtvoreni.push_back(zahtjev);
        }
    }

    if (mojiOtvoreni.empty())
    {
        std::cout << "Nemate otvorenih zahtjeva za zamjenu.\n";
        return;
    }

    std::vector<GrupniTrening> treninzi = UpravljanjeGrupnimTreninzima::ucitajTreninge(putanjaTreninzi);
    sortirajZahtjevePoTerminu(mojiOtvoreni, treninzi);

    std::vector<std::string> opcije;
    opcije.reserve(mojiOtvoreni.size());
    for (const ZahtjevZamjene& zahtjev : mojiOtvoreni)
    {
        const GrupniTrening* trening = pronadjiTreningPoId(treninzi, zahtjev.getTreningId());
        std::string opis = "[Zahtjev #" + std::to_string(zahtjev.getId()) + "] ";
        if (trening != nullptr)
        {
            opis += vrijeme::formatirajVrijeme(trening->getDatumIVrijemePocetka()) +
                    " (" + std::to_string(trening->getTrajanjeMinuti()) + " min) | " +
                    trening->getTipTreninga();
        }
        else
        {
            opis += "Trening ID: " + std::to_string(zahtjev.getTreningId());
        }

        if (!zahtjev.getRazlog().empty())
        {
            opis += " | Razlog: " + zahtjev.getRazlog();
        }
        opcije.push_back(opis);
    }

    int izbor = unos::prikaziMeni("Moji otvoreni zahtjevi za zamjenu", opcije, "Nazad");
    if (izbor == 0)
    {
        return;
    }

    const ZahtjevZamjene& izabrani = mojiOtvoreni[static_cast<std::size_t>(izbor - 1)];
    std::string pitanje = "Potvrditi povlačenje zahtjeva #" + std::to_string(izabrani.getId()) + "?";
    if (unos::prikaziMeni(pitanje, {"Potvrdi povlačenje"}, "Odustani") == 0)
    {
        return;
    }

    std::string poruka;
    povuciZahtjev(korisnickoImeTrenera, izabrani.getId(), poruka, putanjaZahtjevi);
    std::cout << poruka << "\n";
}

bool UpravljanjeZamjenama::prihvatiZahtjev(const std::string& korisnickoImeNovogTrenera,
                                           int zahtjevId,
                                           std::string& poruka,
                                           const std::filesystem::path& putanjaZahtjevi,
                                           const std::filesystem::path& putanjaTreninzi,
                                           const std::filesystem::path& putanjaZaposleni,
                                           const std::filesystem::path& putanjaNalozi,
                                           const std::filesystem::path& putanjaObavjestenja,
                                           const std::filesystem::path& putanjaPrijave)
{
    return izvrsiZamjenuTrenera(zahtjevId,
                                korisnickoImeNovogTrenera,
                                false,
                                poruka,
                                putanjaZahtjevi,
                                putanjaTreninzi,
                                putanjaZaposleni,
                                putanjaNalozi,
                                putanjaObavjestenja,
                                putanjaPrijave);
}

void UpravljanjeZamjenama::prikaziDostupneZamjeneZaTrenera(const std::string& korisnickoImeTrenera,
                                                           const std::filesystem::path& putanjaZahtjevi,
                                                           const std::filesystem::path& putanjaTreninzi,
                                                           const std::filesystem::path& putanjaZaposleni,
                                                           const std::filesystem::path& putanjaNalozi,
                                                           const std::filesystem::path& putanjaObavjestenja,
                                                           const std::filesystem::path& putanjaPrijave)
{
    std::vector<ZahtjevZamjene> dostupni = pronadjiDostupneZahtjeveZaTrenera(
        korisnickoImeTrenera,
        putanjaZahtjevi,
        putanjaTreninzi,
        putanjaZaposleni,
        putanjaNalozi);

    if (dostupni.empty())
    {
        std::cout << "Trenutno nema dostupnih zahtjeva za zamjenu za vašu specijalizaciju i slobodne termine.\n";
        return;
    }

    std::vector<GrupniTrening> sviTreninzi = UpravljanjeGrupnimTreninzima::ucitajTreninge(putanjaTreninzi);
    std::vector<Zaposleni> sviZaposleni = UpravljanjeZaposlenima::ucitajZaposlene(putanjaZaposleni);

    std::vector<std::string> opcije;
    opcije.reserve(dostupni.size());
    for (const ZahtjevZamjene& zahtjev : dostupni)
    {
        const GrupniTrening* trening = pronadjiTreningPoId(sviTreninzi, zahtjev.getTreningId());
        opcije.push_back(formatirajZahtjevZaPrikaz(zahtjev, trening, sviZaposleni));
    }

    int izbor = unos::prikaziMeni("Dostupni zahtjevi za zamjenu (izaberite za preuzimanje)", opcije, "Nazad");
    if (izbor == 0)
    {
        return;
    }

    const ZahtjevZamjene& izabrani = dostupni[static_cast<std::size_t>(izbor - 1)];
    std::string pitanje = "Potvrditi preuzimanje grupnog treninga za zahtjev #" + std::to_string(izabrani.getId()) + "?";
    if (unos::prikaziMeni(pitanje, {"Potvrdi preuzimanje"}, "Odustani") == 0)
    {
        return;
    }

    std::string poruka;
    prihvatiZahtjev(korisnickoImeTrenera,
                    izabrani.getId(),
                    poruka,
                    putanjaZahtjevi,
                    putanjaTreninzi,
                    putanjaZaposleni,
                    putanjaNalozi,
                    putanjaObavjestenja,
                    putanjaPrijave);
    std::cout << poruka << "\n";
}

bool UpravljanjeZamjenama::dodijeliZamjenuOdStraneUprave(int zahtjevId,
                                                         const std::string& korisnickoImeNovogTrenera,
                                                         std::string& poruka,
                                                         const std::filesystem::path& putanjaZahtjevi,
                                                         const std::filesystem::path& putanjaTreninzi,
                                                         const std::filesystem::path& putanjaZaposleni,
                                                         const std::filesystem::path& putanjaNalozi,
                                                         const std::filesystem::path& putanjaObavjestenja,
                                                         const std::filesystem::path& putanjaPrijave)
{
    return izvrsiZamjenuTrenera(zahtjevId,
                                korisnickoImeNovogTrenera,
                                true,
                                poruka,
                                putanjaZahtjevi,
                                putanjaTreninzi,
                                putanjaZaposleni,
                                putanjaNalozi,
                                putanjaObavjestenja,
                                putanjaPrijave);
}

int UpravljanjeZamjenama::otvoriZahtjeveZaDeaktiviranogTrenera(
    const std::string& korisnickoImeTrenera,
    const std::filesystem::path& putanjaZahtjevi,
    const std::filesystem::path& putanjaTreninzi)
{
    std::vector<GrupniTrening> sviTreninzi = UpravljanjeGrupnimTreninzima::ucitajTreninge(putanjaTreninzi);
    std::time_t sada = vrijeme::trenutnoVrijeme();

    std::vector<int> buduciTreningIdovi;
    for (const GrupniTrening& trening : sviTreninzi)
    {
        if (trening.getKorisnickoImeTrenera() == korisnickoImeTrenera &&
            trening.getStatus() == "zakazan" &&
            trening.getDatumIVrijemePocetka() > sada)
        {
            buduciTreningIdovi.push_back(trening.getId());
        }
    }

    if (buduciTreningIdovi.empty())
    {
        return 0;
    }

    int brojOtvorenih = 0;
    SkladisteFajlova::izmijeniRedove(putanjaZahtjevi, [&](std::vector<std::string>& redovi)
    {
        std::vector<ZahtjevZamjene> postojeci;
        postojeci.reserve(redovi.size());
        int maxId = 0;

        for (const std::string& red : redovi)
        {
            ZahtjevZamjene z = ZahtjevZamjene::izReda(red);
            if (z.getId() > maxId)
            {
                maxId = z.getId();
            }
            postojeci.push_back(z);
        }

        for (int treningId : buduciTreningIdovi)
        {
            if (postojiOtvorenZahtjevZaTrening(postojeci, treningId))
            {
                continue;
            }

            ++maxId;
            ZahtjevZamjene noviZahtjev(maxId,
                                       treningId,
                                       korisnickoImeTrenera,
                                       sada,
                                       "Deaktivacija naloga trenera");
            redovi.push_back(noviZahtjev.uRed());
            postojeci.push_back(noviZahtjev);
            ++brojOtvorenih;
        }
    });

    return brojOtvorenih;
}

bool UpravljanjeZamjenama::imaOtvorenZahtjevZaTrening(int treningId,
                                                      const std::filesystem::path& putanjaZahtjevi)
{
    std::vector<ZahtjevZamjene> zahtjevi = ucitajZahtjeve(putanjaZahtjevi);
    return postojiOtvorenZahtjevZaTrening(zahtjevi, treningId);
}

bool UpravljanjeZamjenama::oznaciZahtjevKaoIstekao(int treningId,
                                                   const std::filesystem::path& putanjaZahtjevi)
{
    bool oznacen = false;
    SkladisteFajlova::izmijeniRedove(putanjaZahtjevi, [&](std::vector<std::string>& redovi)
    {
        for (std::string& red : redovi)
        {
            ZahtjevZamjene zahtjev = ZahtjevZamjene::izReda(red);
            if (zahtjev.getTreningId() == treningId && zahtjev.getStatus() == "otvoren")
            {
                zahtjev.setStatus("istekao");
                red = zahtjev.uRed();
                oznacen = true;
            }
        }
    });

    return oznacen;
}

void UpravljanjeZamjenama::prikaziMeniTrenera(const KorisnickiNalog& prijavljeniNalog,
                                              const std::filesystem::path& putanjaZahtjevi,
                                              const std::filesystem::path& putanjaTreninzi,
                                              const std::filesystem::path& putanjaZaposleni,
                                              const std::filesystem::path& putanjaNalozi,
                                              const std::filesystem::path& putanjaObavjestenja,
                                              const std::filesystem::path& putanjaPrijave)
{
    while (true)
    {
        int izbor = unos::prikaziMeni(
            "Zahtjevi za zamjenu trenera",
            {"Pošalji zahtjev za zamjenu",
             "Povuci sopstveni zahtjev za zamjenu",
             "Dostupne zamjene"},
            "Nazad");

        if (izbor == 0)
        {
            break;
        }

        dogadjaji::obradiVremenskeDogadjaje();
        if (izbor == 1)
        {
            posaljiZahtjevInteraktivno(prijavljeniNalog.getKorisnickoIme(), putanjaZahtjevi, putanjaTreninzi);
        }
        else if (izbor == 2)
        {
            povuciZahtjevInteraktivno(prijavljeniNalog.getKorisnickoIme(), putanjaZahtjevi, putanjaTreninzi);
        }
        else if (izbor == 3)
        {
            prikaziDostupneZamjeneZaTrenera(prijavljeniNalog.getKorisnickoIme(),
                                            putanjaZahtjevi,
                                            putanjaTreninzi,
                                            putanjaZaposleni,
                                            putanjaNalozi,
                                            putanjaObavjestenja,
                                            putanjaPrijave);
        }
        unos::pauziraj();
        unos::ocistiEkran();
    }
}

void UpravljanjeZamjenama::prikaziMeniUprave(const std::filesystem::path& putanjaZahtjevi,
                                             const std::filesystem::path& putanjaTreninzi,
                                             const std::filesystem::path& putanjaZaposleni,
                                             const std::filesystem::path& putanjaNalozi,
                                             const std::filesystem::path& putanjaObavjestenja,
                                             const std::filesystem::path& putanjaPrijave)
{
    while (true)
    {
        dogadjaji::obradiVremenskeDogadjaje();

        std::vector<ZahtjevZamjene> otvoreni = pronadjiOtvoreneZahtjeve(putanjaZahtjevi, putanjaTreninzi);
        if (otvoreni.empty())
        {
            std::cout << "Trenutno nema otvorenih zahtjeva za zamjenu trenera.\n";
            unos::pauziraj();
            unos::ocistiEkran();
            return;
        }

        std::vector<GrupniTrening> sviTreninzi = UpravljanjeGrupnimTreninzima::ucitajTreninge(putanjaTreninzi);
        std::vector<Zaposleni> sviZaposleni = UpravljanjeZaposlenima::ucitajZaposlene(putanjaZaposleni);
        std::vector<KorisnickiNalog> sviNalozi = UpravljanjeNalozima::ucitajNaloge(putanjaNalozi);

        std::vector<std::vector<Zaposleni>> slobodniPoZahtjevu;
        slobodniPoZahtjevu.reserve(otvoreni.size());

        std::vector<std::string> opcijeZahtjeva;
        opcijeZahtjeva.reserve(otvoreni.size());

        for (const ZahtjevZamjene& zahtjev : otvoreni)
        {
            const GrupniTrening* trening = pronadjiTreningPoId(sviTreninzi, zahtjev.getTreningId());
            std::vector<Zaposleni> slobodni;
            if (trening != nullptr)
            {
                slobodni = pronadjiSlobodneTrenereIzPodataka(*trening, sviTreninzi, sviZaposleni, sviNalozi);
            }

            std::string opis = formatirajZahtjevZaPrikaz(zahtjev, trening, sviZaposleni) +
                               " | Slobodnih trenera: " + std::to_string(slobodni.size());
            opcijeZahtjeva.push_back(opis);
            slobodniPoZahtjevu.push_back(std::move(slobodni));
        }

        int izborZahtjeva = unos::prikaziMeni(
            "Otvoreni zahtjevi za zamjenu trenera (izaberite za pregled slobodnih trenera / dodjelu)",
            opcijeZahtjeva,
            "Nazad");

        if (izborZahtjeva == 0)
        {
            break;
        }

        std::size_t indeks = static_cast<std::size_t>(izborZahtjeva - 1);
        const ZahtjevZamjene& izabraniZahtjev = otvoreni[indeks];
        const std::vector<Zaposleni>& slobodniTreneri = slobodniPoZahtjevu[indeks];

        if (slobodniTreneri.empty())
        {
            std::cout << "Trenutno nema slobodnih trenera odgovarajuće specijalizacije za ovaj termin.\n";
            unos::pauziraj();
            unos::ocistiEkran();
            continue;
        }

        std::vector<std::string> opcijeTrenera;
        opcijeTrenera.reserve(slobodniTreneri.size());
        for (const Zaposleni& trener : slobodniTreneri)
        {
            opcijeTrenera.push_back(trener.getIme() + " " + trener.getPrezime() +
                                    " (" + trener.getKorisnickoIme() + ")");
        }

        int izborTrenera = unos::prikaziMeni(
            "Slobodni treneri za zahtjev #" + std::to_string(izabraniZahtjev.getId()) +
                " (izaberite za ručnu dodjelu)",
            opcijeTrenera,
            "Nazad");

        if (izborTrenera == 0)
        {
            unos::ocistiEkran();
            continue;
        }

        const Zaposleni& izabraniTrener = slobodniTreneri[static_cast<std::size_t>(izborTrenera - 1)];
        std::string opisTrenera = izabraniTrener.getIme() + " " + izabraniTrener.getPrezime() +
                                  " (" + izabraniTrener.getKorisnickoIme() + ")";
        std::string pitanje = "Potvrditi dodjelu treninga treneru " + opisTrenera +
                              " za zahtjev #" + std::to_string(izabraniZahtjev.getId()) + "?";

        if (unos::prikaziMeni(pitanje, {"Potvrdi dodjelu"}, "Odustani") == 0)
        {
            unos::ocistiEkran();
            continue;
        }

        dogadjaji::obradiVremenskeDogadjaje();
        std::string poruka;
        dodijeliZamjenuOdStraneUprave(izabraniZahtjev.getId(),
                                      izabraniTrener.getKorisnickoIme(),
                                      poruka,
                                      putanjaZahtjevi,
                                      putanjaTreninzi,
                                      putanjaZaposleni,
                                      putanjaNalozi,
                                      putanjaObavjestenja,
                                      putanjaPrijave);
        std::cout << poruka << "\n";
        unos::pauziraj();
        unos::ocistiEkran();
    }
}
