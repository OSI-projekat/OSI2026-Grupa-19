#include "UpravljanjeNapretkom.h"
#include "Clanarina.h"
#include "SkladisteFajlova.h"
#include "Unos.h"
#include "UpravljanjeClanovima.h"
#include "Vrijeme.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace
{
    const double MAX_TJELESNA_MASA = 400.0;
    const double MAX_PROCENAT_MASTI = 100.0;
    const double MAX_OBIM = 300.0;

    struct ZbirPaketaKlijenta
    {
        std::vector<std::string> naziviPaketa;
        int preostaloTermina = 0;
    };

    bool jeAktivnaPersonalnaZaTrenera(const Clanarina& clanarina, const std::string& trenerId)
    {
        return clanarina.getTip() == "personalni" &&
               clanarina.getStatus() == "aktivan" &&
               clanarina.getKorisnickoImeTrenera() == trenerId &&
               clanarina.getDatumPocetka() <= vrijeme::trenutnoVrijeme() &&
               clanarina.getPreostaloTermina() > 0;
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

    std::string uMalaSlova(const std::string& tekst)
    {
        std::string rezultat = tekst;
        for (char& znak : rezultat)
        {
            znak = static_cast<char>(std::tolower(static_cast<unsigned char>(znak)));
        }
        return rezultat;
    }

    std::string spojiNazivePaketa(const std::vector<std::string>& nazivi)
    {
        std::string rezultat;
        for (std::size_t i = 0; i < nazivi.size(); ++i)
        {
            if (i > 0)
            {
                rezultat += ", ";
            }
            rezultat += nazivi[i];
        }
        return rezultat;
    }

    std::string formatirajStavkuKlijenta(const AktivniKlijentTrenera& klijent)
    {
        return "ID: " + std::to_string(klijent.clan.getId()) +
               " | " + klijent.clan.getIme() + " " + klijent.clan.getPrezime() +
               " | Paket: " + klijent.nazivPaketa +
               " | Preostalo termina: " + std::to_string(klijent.preostaloTermina);
    }

    std::string formatirajBroj(double vrijednost)
    {
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(2) << vrijednost;
        return oss.str();
    }

    std::time_t normalizujDatum(std::time_t vrijeme)
    {
        std::time_t rezultat = 0;
        if (vrijeme <= 0 || !vrijeme::parsirajDatum(vrijeme::formatirajDatum(vrijeme), rezultat))
        {
            return 0;
        }
        return rezultat;
    }

    bool uporediHronoloski(const ZapisNapretka& prvi, const ZapisNapretka& drugi)
    {
        if (prvi.getDatum() != drugi.getDatum())
        {
            return prvi.getDatum() < drugi.getDatum();
        }
        return prvi.getId() < drugi.getId();
    }

    std::time_t unesiDatumMjerenja(std::time_t danas)
    {
        std::string poruka = "Datum mjerenja (DD.MM.GGGG., Enter za današnji - " +
                             vrijeme::formatirajDatum(danas) + "): ";
        while (true)
        {
            std::string linija = unos::unesiOpcioniTekst(poruka);
            if (linija.empty())
            {
                return danas;
            }

            std::time_t datum = 0;
            if (!vrijeme::parsirajDatum(linija, datum))
            {
                std::cout << "Greška: datum nije ispravan. Primjer: 25.12.2026.\n";
                continue;
            }

            if (datum > danas)
            {
                std::cout << "Greška: datum mjerenja ne može biti u budućnosti.\n";
                continue;
            }

            return datum;
        }
    }

    double unesiDecimalnuMjeru(const std::string& poruka,
                               double najveci,
                               bool dozvoliNulu,
                               const std::string& porukaZaGornjuGranicu = "")
    {
        while (true)
        {
            std::string linija = unos::unesiTekst(poruka);
            std::replace(linija.begin(), linija.end(), ',', '.');

            if (linija.find_first_not_of("0123456789.-") != std::string::npos)
            {
                std::cout << "Greška: unesite ispravan broj, npr. 75,5.\n";
                continue;
            }

            std::size_t procitano = 0;
            try
            {
                double broj = std::stod(linija, &procitano);
                if (procitano != linija.size() || !std::isfinite(broj))
                {
                    std::cout << "Greška: unesite ispravan broj, npr. 75,5.\n";
                    continue;
                }

                if (broj < 0.0)
                {
                    std::cout << "Greška: vrijednost ne može biti negativna.\n";
                    continue;
                }

                // u fajl se upisuju dvije decimale, pa se i provjera radi na zaokruženom broju
                broj = std::round(broj * 100.0) / 100.0;
                if (!dozvoliNulu && broj == 0.0)
                {
                    std::cout << "Greška: vrijednost mora biti veća od 0.\n";
                    continue;
                }

                if (broj > najveci)
                {
                    if (!porukaZaGornjuGranicu.empty())
                    {
                        std::cout << porukaZaGornjuGranicu << "\n";
                    }
                    else
                    {
                        std::cout << "Greška: vrijednost ne može biti veća od "
                                  << formatirajBroj(najveci) << ".\n";
                    }
                    continue;
                }

                return broj;
            }
            catch (const std::invalid_argument&)
            {
                std::cout << "Greška: unesite ispravan broj, npr. 75,5.\n";
            }
            catch (const std::out_of_range&)
            {
                std::cout << "Greška: broj je izvan dozvoljenog opsega.\n";
            }
        }
    }

    void unesiNoviZapisNapretka(const KorisnickiNalog& prijavljeniNalog,
                                const AktivniKlijentTrenera& klijent,
                                const std::vector<ZapisNapretka>& postojeciZapisi,
                                const std::filesystem::path& putanjaClanarine,
                                const std::filesystem::path& putanjaNapredak)
    {
        std::cout << "\n=== Novi zapis napretka ===\n";
        std::cout << "Član: " << klijent.clan.getIme() << " " << klijent.clan.getPrezime()
                  << " (ID: " << klijent.clan.getId() << ")\n\n";

        std::time_t sada = vrijeme::trenutnoVrijeme();
        std::time_t danas = normalizujDatum(sada);

        std::time_t datum = unesiDatumMjerenja(danas);
        double tjelesnaMasa = unesiDecimalnuMjeru(
            "Tjelesna masa (kg): ",
            MAX_TJELESNA_MASA,
            false);
        double procenatMasti = unesiDecimalnuMjeru(
            "Procenat masti (%): ",
            MAX_PROCENAT_MASTI,
            true,
            "Greška: procenat masti mora biti u opsegu od 0 do 100.");
        double misicnaMasa = unesiDecimalnuMjeru(
            "Mišićna masa (kg): ",
            tjelesnaMasa,
            false,
            "Greška: mišićna masa ne može biti veća od tjelesne mase (" +
                formatirajBroj(tjelesnaMasa) + " kg).");
        double obimGrudi = unesiDecimalnuMjeru(
            "Obim grudi (cm): ",
            MAX_OBIM,
            false);
        double obimStruka = unesiDecimalnuMjeru(
            "Obim struka (cm): ",
            MAX_OBIM,
            false);
        double obimKukova = unesiDecimalnuMjeru(
            "Obim kukova (cm): ",
            MAX_OBIM,
            false);

        std::string uneseniPlan;
        std::string planZaPrikaz;
        if (postojeciZapisi.empty())
        {
            uneseniPlan = unos::unesiTekst("Plan treninga: ");
            planZaPrikaz = uneseniPlan;
        }
        else
        {
            uneseniPlan = unos::unesiOpcioniTekst(
                "Ažurirani plan treninga (Enter za zadržavanje trenutnog): ");
            planZaPrikaz = uneseniPlan.empty()
                ? postojeciZapisi.back().getPlanTreninga()
                : uneseniPlan;
        }

        std::cout << "\n--- Pregled unesenih podataka ---\n";
        std::cout << "Datum: " << vrijeme::formatirajDatum(datum) << "\n";
        std::cout << "Tjelesna masa: " << formatirajBroj(tjelesnaMasa) << " kg\n";
        std::cout << "Procenat masti: " << formatirajBroj(procenatMasti) << " %\n";
        std::cout << "Mišićna masa: " << formatirajBroj(misicnaMasa) << " kg\n";
        std::cout << "Obim grudi: " << formatirajBroj(obimGrudi) << " cm\n";
        std::cout << "Obim struka: " << formatirajBroj(obimStruka) << " cm\n";
        std::cout << "Obim kukova: " << formatirajBroj(obimKukova) << " cm\n";
        std::cout << "Plan treninga: " << planZaPrikaz << "\n";

        int potvrda = unos::prikaziMeni("Sačuvati zapis napretka?", {"Potvrdi"}, "Odustani");
        if (potvrda == 0)
        {
            std::cout << "Unos zapisa je otkazan.\n";
            unos::pauziraj();
            unos::ocistiEkran();
            return;
        }

        std::string poruka;
        UpravljanjeNapretkom::dodajZapisNapretka(
            prijavljeniNalog.getKorisnickoIme(),
            klijent.clan.getId(),
            datum,
            tjelesnaMasa,
            procenatMasti,
            misicnaMasa,
            obimGrudi,
            obimStruka,
            obimKukova,
            uneseniPlan,
            poruka,
            putanjaNapredak,
            putanjaClanarine);

        std::cout << poruka << "\n";
        unos::pauziraj();
        unos::ocistiEkran();
    }

    void prikaziNapredakClanaZaTrenera(const KorisnickiNalog& prijavljeniNalog,
                                       const AktivniKlijentTrenera& klijent,
                                       const std::filesystem::path& putanjaClanarine,
                                       const std::filesystem::path& putanjaNapredak)
    {
        while (true)
        {
            std::vector<ZapisNapretka> zapisi = UpravljanjeNapretkom::ucitajZapiseZaClana(
                klijent.clan.getId(),
                putanjaNapredak);

            std::cout << "\n=== Evidencija napretka člana ===\n";
            std::cout << formatirajStavkuKlijenta(klijent) << "\n\n";
            UpravljanjeNapretkom::prikaziIstorijuIPlan(zapisi);

            int izbor = unos::prikaziMeni(
                "Opcije za člana " + klijent.clan.getIme() + " " + klijent.clan.getPrezime(),
                {"Unos novog zapisa napretka"},
                "Nazad");

            if (izbor == 0)
            {
                return;
            }

            unesiNoviZapisNapretka(
                prijavljeniNalog,
                klijent,
                zapisi,
                putanjaClanarine,
                putanjaNapredak);
        }
    }
}

std::vector<ZapisNapretka> UpravljanjeNapretkom::ucitajZapise(
    const std::filesystem::path& putanjaNapredak)
{
    std::vector<ZapisNapretka> zapisi;
    for (const std::string& red : SkladisteFajlova::procitajRedove(putanjaNapredak))
    {
        zapisi.push_back(ZapisNapretka::izReda(red));
    }
    return zapisi;
}

std::vector<ZapisNapretka> UpravljanjeNapretkom::ucitajZapiseZaClana(
    int clanId,
    const std::filesystem::path& putanjaNapredak)
{
    std::vector<ZapisNapretka> zapisiClana;
    for (const ZapisNapretka& zapis : ucitajZapise(putanjaNapredak))
    {
        if (zapis.getClanId() == clanId)
        {
            zapisiClana.push_back(zapis);
        }
    }

    std::sort(zapisiClana.begin(), zapisiClana.end(), uporediHronoloski);
    return zapisiClana;
}

std::vector<ZapisNapretka> UpravljanjeNapretkom::ucitajZapiseZaPrijavljenogClana(
    const KorisnickiNalog& prijavljeniNalog,
    const std::filesystem::path& putanjaClanovi,
    const std::filesystem::path& putanjaNapredak)
{
    if (prijavljeniNalog.getUloga() != "clan")
    {
        return {};
    }

    std::optional<Clan> clan = pronadjiClanaPoKorisnickomImenu(
        prijavljeniNalog.getKorisnickoIme(),
        putanjaClanovi);
    if (!clan.has_value())
    {
        return {};
    }

    return ucitajZapiseZaClana(clan.value().getId(), putanjaNapredak);
}

std::vector<AktivniKlijentTrenera> UpravljanjeNapretkom::pronadjiAktivneKlijenteTrenera(
    const std::string& trenerId,
    const std::filesystem::path& putanjaClanovi,
    const std::filesystem::path& putanjaClanarine)
{
    std::map<int, ZbirPaketaKlijenta> paketiPoClanu;
    for (const std::string& red : SkladisteFajlova::procitajRedove(putanjaClanarine))
    {
        Clanarina clanarina = Clanarina::izReda(red);
        if (!jeAktivnaPersonalnaZaTrenera(clanarina, trenerId))
        {
            continue;
        }

        ZbirPaketaKlijenta& zbir = paketiPoClanu[clanarina.getClanId()];
        zbir.preostaloTermina += clanarina.getPreostaloTermina();
        if (std::find(zbir.naziviPaketa.begin(),
                      zbir.naziviPaketa.end(),
                      clanarina.getNazivPaketa()) == zbir.naziviPaketa.end())
        {
            zbir.naziviPaketa.push_back(clanarina.getNazivPaketa());
        }
    }

    std::vector<AktivniKlijentTrenera> rezultat;
    if (paketiPoClanu.empty())
    {
        return rezultat;
    }

    std::map<int, Clan> clanoviPoId;
    for (const Clan& clan : UpravljanjeClanovima::ucitajClanove(putanjaClanovi))
    {
        clanoviPoId[clan.getId()] = clan;
    }

    for (const auto& par : paketiPoClanu)
    {
        auto itClan = clanoviPoId.find(par.first);
        if (itClan == clanoviPoId.end())
        {
            continue;
        }

        AktivniKlijentTrenera stavka;
        stavka.clan = itClan->second;
        stavka.nazivPaketa = spojiNazivePaketa(par.second.naziviPaketa);
        stavka.preostaloTermina = par.second.preostaloTermina;
        rezultat.push_back(stavka);
    }

    return rezultat;
}

bool UpravljanjeNapretkom::imaAktivnogKlijenta(
    const std::string& trenerId,
    int clanId,
    const std::filesystem::path& putanjaClanarine)
{
    for (const std::string& red : SkladisteFajlova::procitajRedove(putanjaClanarine))
    {
        Clanarina clanarina = Clanarina::izReda(red);
        if (clanarina.getClanId() == clanId &&
            jeAktivnaPersonalnaZaTrenera(clanarina, trenerId))
        {
            return true;
        }
    }
    return false;
}

std::vector<AktivniKlijentTrenera> UpravljanjeNapretkom::filtrirajKlijentePoImenu(
    const std::vector<AktivniKlijentTrenera>& klijenti,
    const std::string& pojam)
{
    std::string trazeniPojam = uMalaSlova(pojam);
    std::vector<AktivniKlijentTrenera> filtrirani;

    for (const AktivniKlijentTrenera& klijent : klijenti)
    {
        std::string punoIme = uMalaSlova(klijent.clan.getIme() + " " + klijent.clan.getPrezime());
        if (punoIme.find(trazeniPojam) != std::string::npos)
        {
            filtrirani.push_back(klijent);
        }
    }

    return filtrirani;
}

bool UpravljanjeNapretkom::dodajZapisNapretka(
    const std::string& trenerId,
    int clanId,
    std::time_t datum,
    double tjelesnaMasa,
    double procenatMasti,
    double misicnaMasa,
    double obimGrudi,
    double obimStruka,
    double obimKukova,
    const std::string& planTreninga,
    std::string& poruka,
    const std::filesystem::path& putanjaNapredak,
    const std::filesystem::path& putanjaClanarine,
    std::optional<std::time_t> referentnoVrijeme)
{
    if (trenerId.empty() || clanId <= 0)
    {
        poruka = "Greška: neispravni podaci o treneru ili članu.";
        return false;
    }

    if (!imaAktivnogKlijenta(trenerId, clanId, putanjaClanarine))
    {
        poruka = "Greška: nemate aktivan paket personalnih treninga sa ovim članom.";
        return false;
    }

    std::time_t sada = referentnoVrijeme.has_value()
        ? referentnoVrijeme.value()
        : vrijeme::trenutnoVrijeme();
    std::time_t danas = normalizujDatum(sada);
    std::time_t datumZapisa = normalizujDatum(datum);

    if (datumZapisa <= 0)
    {
        poruka = "Greška: datum mjerenja nije ispravan.";
        return false;
    }

    if (datumZapisa > danas)
    {
        poruka = "Greška: datum mjerenja ne može biti u budućnosti.";
        return false;
    }

    if (!std::isfinite(tjelesnaMasa) || !(tjelesnaMasa > 0.0) || tjelesnaMasa > MAX_TJELESNA_MASA)
    {
        poruka = "Greška: tjelesna masa mora biti veća od 0 i najviše " +
                 formatirajBroj(MAX_TJELESNA_MASA) + " kg.";
        return false;
    }

    if (!std::isfinite(procenatMasti) || procenatMasti < 0.0 || procenatMasti > MAX_PROCENAT_MASTI)
    {
        poruka = "Greška: procenat masti mora biti u opsegu od 0 do 100.";
        return false;
    }

    if (!std::isfinite(misicnaMasa) || !(misicnaMasa > 0.0) || misicnaMasa > tjelesnaMasa)
    {
        poruka = "Greška: mišićna masa mora biti veća od 0 i ne može biti veća od tjelesne mase.";
        return false;
    }

    if (!std::isfinite(obimGrudi) || !(obimGrudi > 0.0) || obimGrudi > MAX_OBIM)
    {
        poruka = "Greška: obim grudi mora biti veći od 0 i najviše " +
                 formatirajBroj(MAX_OBIM) + " cm.";
        return false;
    }

    if (!std::isfinite(obimStruka) || !(obimStruka > 0.0) || obimStruka > MAX_OBIM)
    {
        poruka = "Greška: obim struka mora biti veći od 0 i najviše " +
                 formatirajBroj(MAX_OBIM) + " cm.";
        return false;
    }

    if (!std::isfinite(obimKukova) || !(obimKukova > 0.0) || obimKukova > MAX_OBIM)
    {
        poruka = "Greška: obim kukova mora biti veći od 0 i najviše " +
                 formatirajBroj(MAX_OBIM) + " cm.";
        return false;
    }

    bool sacuvano = false;
    SkladisteFajlova::izmijeniRedove(putanjaNapredak, [&](std::vector<std::string>& redovi)
    {
        int najveciId = 0;
        std::optional<ZapisNapretka> najnovijiZapisClana;

        for (const std::string& red : redovi)
        {
            ZapisNapretka postojeci = ZapisNapretka::izReda(red);
            if (postojeci.getId() > najveciId)
            {
                najveciId = postojeci.getId();
            }

            if (postojeci.getClanId() == clanId)
            {
                if (!najnovijiZapisClana.has_value() ||
                    uporediHronoloski(najnovijiZapisClana.value(), postojeci))
                {
                    najnovijiZapisClana = postojeci;
                }
            }
        }

        std::string konacniPlan = planTreninga;
        if (konacniPlan.empty())
        {
            if (!najnovijiZapisClana.has_value())
            {
                poruka = "Greška: plan treninga je obavezan za prvi zapis napretka.";
                return;
            }
            konacniPlan = najnovijiZapisClana.value().getPlanTreninga();
        }

        ZapisNapretka noviZapis(
            najveciId + 1,
            clanId,
            trenerId,
            datumZapisa,
            tjelesnaMasa,
            procenatMasti,
            misicnaMasa,
            obimGrudi,
            obimStruka,
            obimKukova,
            konacniPlan);

        redovi.push_back(noviZapis.uRed());
        poruka = "Zapis napretka je uspješno sačuvan.";
        sacuvano = true;
    });

    return sacuvano;
}

void UpravljanjeNapretkom::prikaziIstorijuIPlan(const std::vector<ZapisNapretka>& zapisi)
{
    if (zapisi.empty())
    {
        std::cout << "Još nema zabilježenih podataka o napretku.\n";
        return;
    }

    std::cout << "--- Istorija mjerenja ---\n";
    for (std::size_t i = 0; i < zapisi.size(); ++i)
    {
        const ZapisNapretka& zapis = zapisi[i];
        std::cout << (i + 1) << ". Datum: " << vrijeme::formatirajDatum(zapis.getDatum())
                  << " | Trener: " << zapis.getTrenerId() << "\n";
        std::cout << "   Tjelesna masa: " << formatirajBroj(zapis.getTjelesnaMasa()) << " kg"
                  << " | Procenat masti: " << formatirajBroj(zapis.getProcenatMasti()) << " %"
                  << " | Mišićna masa: " << formatirajBroj(zapis.getMisicnaMasa()) << " kg\n";
        std::cout << "   Obimi (cm) -> Grudi: " << formatirajBroj(zapis.getObimGrudi())
                  << " | Struk: " << formatirajBroj(zapis.getObimStruka())
                  << " | Kukovi: " << formatirajBroj(zapis.getObimKukova()) << "\n";
        std::cout << "   Plan treninga: " << zapis.getPlanTreninga() << "\n";
    }

    std::cout << "\nAktuelni plan treninga: " << zapisi.back().getPlanTreninga() << "\n";
}

void UpravljanjeNapretkom::prikaziMeniTrenera(
    const KorisnickiNalog& prijavljeniNalog,
    const std::filesystem::path& putanjaClanovi,
    const std::filesystem::path& putanjaClanarine,
    const std::filesystem::path& putanjaNapredak)
{
    if (prijavljeniNalog.getUloga() != "trener")
    {
        std::cout << "Greška: nemate pristup evidenciji napretka članova.\n";
        unos::pauziraj();
        unos::ocistiEkran();
        return;
    }

    std::string aktivniFilter;

    while (true)
    {
        std::vector<AktivniKlijentTrenera> sviKlijenti = pronadjiAktivneKlijenteTrenera(
            prijavljeniNalog.getKorisnickoIme(),
            putanjaClanovi,
            putanjaClanarine);

        if (sviKlijenti.empty())
        {
            std::cout << "Trenutno nemate članova sa aktivnim paketom personalnih treninga.\n";
            unos::pauziraj();
            unos::ocistiEkran();
            return;
        }

        std::vector<AktivniKlijentTrenera> prikazani = aktivniFilter.empty()
            ? sviKlijenti
            : filtrirajKlijentePoImenu(sviKlijenti, aktivniFilter);

        if (prikazani.empty())
        {
            std::cout << "Nije pronađen nijedan aktivan klijent za pojam \"" << aktivniFilter << "\".\n";
            aktivniFilter.clear();
            unos::pauziraj();
            unos::ocistiEkran();
            continue;
        }

        std::vector<std::string> opcije;
        for (const AktivniKlijentTrenera& klijent : prikazani)
        {
            opcije.push_back(formatirajStavkuKlijenta(klijent));
        }

        std::size_t indeksPretrage = opcije.size() + 1;
        opcije.push_back("Pretraga po imenu");

        std::size_t indeksPrikaziSve = 0;
        if (!aktivniFilter.empty())
        {
            indeksPrikaziSve = opcije.size() + 1;
            opcije.push_back("Prikaži sve aktivne klijente");
        }

        std::string naslov = aktivniFilter.empty()
            ? "Evidencija napretka - Aktivni klijenti"
            : "Evidencija napretka - Rezultati pretrage (\"" + aktivniFilter + "\")";

        int izbor = unos::prikaziMeni(naslov, opcije, "Nazad");
        if (izbor == 0)
        {
            return;
        }

        std::size_t izborIndeks = static_cast<std::size_t>(izbor);
        if (izborIndeks == indeksPretrage)
        {
            aktivniFilter = unos::unesiTekst("Unesite ime ili prezime člana za pretragu: ");
            unos::ocistiEkran();
            continue;
        }

        if (indeksPrikaziSve != 0 && izborIndeks == indeksPrikaziSve)
        {
            aktivniFilter.clear();
            continue;
        }

        const AktivniKlijentTrenera& izabrani = prikazani[izborIndeks - 1];
        prikaziNapredakClanaZaTrenera(
            prijavljeniNalog,
            izabrani,
            putanjaClanarine,
            putanjaNapredak);
    }
}

void UpravljanjeNapretkom::prikaziPregledClana(
    const KorisnickiNalog& prijavljeniNalog,
    const std::filesystem::path& putanjaClanovi,
    const std::filesystem::path& putanjaNapredak)
{
    if (prijavljeniNalog.getUloga() != "clan")
    {
        std::cout << "Greška: nemate pristup pregledu napretka člana.\n";
        unos::pauziraj();
        unos::ocistiEkran();
        return;
    }

    std::optional<Clan> clan = pronadjiClanaPoKorisnickomImenu(
        prijavljeniNalog.getKorisnickoIme(),
        putanjaClanovi);
    if (!clan.has_value())
    {
        std::cout << "Greška: podaci člana nisu pronađeni u evidenciji.\n";
        unos::pauziraj();
        unos::ocistiEkran();
        return;
    }

    std::vector<ZapisNapretka> zapisi = ucitajZapiseZaClana(
        clan.value().getId(),
        putanjaNapredak);

    std::cout << "\n=== Moj napredak ===\n";
    std::cout << "Član: " << clan.value().getIme() << " " << clan.value().getPrezime() << "\n\n";
    prikaziIstorijuIPlan(zapisi);

    unos::pauziraj();
    unos::ocistiEkran();
}
