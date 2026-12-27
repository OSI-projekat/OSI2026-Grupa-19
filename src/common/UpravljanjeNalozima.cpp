#include "UpravljanjeNalozima.h"
#include "UpravljanjeZaposlenima.h"
#include "Lozinka.h"
#include "SkladisteFajlova.h"
#include "Unos.h"
#include "Vrijeme.h"

#include <iostream>
#include <stdexcept>
#include <string>

namespace
{
    constexpr std::size_t MAX_NEUSPJESNIH_POKUSAJA = 5;
    constexpr std::time_t TRAJANJE_ZAKLJUCAVANJA_SEKUNDI = 5 * 60;

    bool ulogaPripadaProgramu(const std::string& uloga, const std::string& tipPrograma)
    {
        if (tipPrograma == "clanovi")
        {
            return uloga == "clan";
        }
        if (tipPrograma == "zaposleni")
        {
            return uloga == "recepcija" || uloga == "trener" || uloga == "uprava";
        }
        throw std::invalid_argument("Nepoznat tip programa: " + tipPrograma);
    }

    void azurirajStanjePrijave(const std::filesystem::path& putanja,
                               const std::string& korisnickoIme,
                               std::size_t brNeuspjesnihPokusaja,
                               std::time_t vrijemeZakljucavanja)
    {
        SkladisteFajlova::izmijeniRedove(putanja, [&](std::vector<std::string>& redovi)
        {
            for (std::string& red : redovi)
            {
                KorisnickiNalog nalog = KorisnickiNalog::izReda(red);
                if (nalog.getKorisnickoIme() == korisnickoIme)
                {
                    nalog.setBrNeuspjesnihPokusaja(brNeuspjesnihPokusaja);
                    nalog.setVrijemeZakljucavanja(vrijemeZakljucavanja);
                    red = nalog.uRed();
                    break;
                }
            }
        });
    }
}

std::vector<KorisnickiNalog> UpravljanjeNalozima::ucitajNaloge(
    const std::filesystem::path& putanja)
{
    std::vector<std::string> redovi = SkladisteFajlova::procitajRedove(putanja);
    std::vector<KorisnickiNalog> nalozi;
    nalozi.reserve(redovi.size());

    for (const std::string& red : redovi)
    {
        nalozi.push_back(KorisnickiNalog::izReda(red));
    }

    return nalozi;
}

void UpravljanjeNalozima::provjeriInicijalnogAdmina(
    const std::filesystem::path& putanja)
{
    std::vector<KorisnickiNalog> nalozi = ucitajNaloge(putanja);
    for (const KorisnickiNalog& nalog : nalozi)
    {
        if (nalog.getKorisnickoIme() == "admin" && !nalog.getHesLozinke().empty())
        {
            return;
        }
    }

    std::cout << "\nPrvo pokretanje: lozinka za nalog 'admin' još nije postavljena.\n";

    std::string hes;
    while (true)
    {
        std::string novaLozinka = unos::unesiLozinku("Unesite lozinku za nalog 'admin': ");
        if (!lozinka::jeIspravna(novaLozinka))
        {
            std::cout << "Greška: lozinka mora imati najmanje 8 znakova, bar jedno slovo i bar jedan broj.\n";
            continue;
        }

        std::string potvrda = unos::unesiLozinku("Potvrdite lozinku: ");
        if (novaLozinka != potvrda)
        {
            std::cout << "Greška: lozinke se ne podudaraju. Pokušajte ponovo.\n";
            continue;
        }

        hes = lozinka::hesiraj(novaLozinka);
        break;
    }

    SkladisteFajlova::izmijeniRedove(putanja, [&hes](std::vector<std::string>& redovi)
    {
        bool pronadjenAdmin = false;
        for (std::string& red : redovi)
        {
            KorisnickiNalog nalog = KorisnickiNalog::izReda(red);
            if (nalog.getKorisnickoIme() == "admin")
            {
                nalog.setHesLozinke(hes);
                red = nalog.uRed();
                pronadjenAdmin = true;
                break;
            }
        }

        if (!pronadjenAdmin)
        {
            KorisnickiNalog adminNalog("admin", hes, "uprava");
            redovi.push_back(adminNalog.uRed());
        }
    });

    std::cout << "Lozinka za nalog 'admin' je uspješno postavljena.\n";
    unos::pauziraj();
    unos::ocistiEkran();
}

std::optional<KorisnickiNalog> UpravljanjeNalozima::prijaviSe(
    const std::string& tipPrograma,
    const std::filesystem::path& putanja)
{
    if (tipPrograma != "clanovi" && tipPrograma != "zaposleni")
    {
        throw std::invalid_argument("Nepoznat tip programa: " + tipPrograma);
    }

    std::cout << "\n=== Prijava na sistem ===\n";

    while (true)
    {
        std::string korisnickoIme = unos::unesiTekst("Korisničko ime (0 za povratak): ");
        if (korisnickoIme == "0")
        {
            unos::ocistiEkran();
            return std::nullopt;
        }

        std::vector<KorisnickiNalog> nalozi = ucitajNaloge(putanja);
        std::optional<KorisnickiNalog> pronadjeniNalog;
        for (const KorisnickiNalog& nalog : nalozi)
        {
            if (nalog.getKorisnickoIme() == korisnickoIme)
            {
                pronadjeniNalog = nalog;
                break;
            }
        }

        if (!pronadjeniNalog.has_value())
        {
            std::cout << "Greška: korisničko ime '" << korisnickoIme << "' ne postoji.\n";
            continue;
        }

        KorisnickiNalog nalog = pronadjeniNalog.value();

        if (!ulogaPripadaProgramu(nalog.getUloga(), tipPrograma))
        {
            if (nalog.getUloga() == "clan")
            {
                std::cout << "Greška: ovaj nalog pripada Programu za članove.\n";
            }
            else
            {
                std::cout << "Greška: ovaj nalog pripada Programu za zaposlene.\n";
            }
            continue;
        }

        if (nalog.getStatusAktivnosti() != "aktivan")
        {
            std::cout << "Greška: nalog je neaktivan.\n";
            continue;
        }

        std::time_t sada = vrijeme::trenutnoVrijeme();
        if (nalog.getVrijemeZakljucavanja() != 0)
        {
            if (sada < nalog.getVrijemeZakljucavanja())
            {
                long long preostaloSekundi =
                    static_cast<long long>(nalog.getVrijemeZakljucavanja() - sada);
                long long minuti = preostaloSekundi / 60;
                long long sekunde = preostaloSekundi % 60;
                std::cout << "Greška: nalog je privremeno zaključan. Preostalo vrijeme: "
                          << minuti << " min " << sekunde << " sek.\n";
                continue;
            }

            // Zaključavanje je isteklo: resetuj brojač i vrijeme zaključavanja
            nalog.setBrNeuspjesnihPokusaja(0);
            nalog.setVrijemeZakljucavanja(0);
            azurirajStanjePrijave(putanja, nalog.getKorisnickoIme(), 0, 0);
        }

        std::string unijetaLozinka = unos::unesiLozinku("Lozinka: ");
        if (lozinka::provjeri(unijetaLozinka, nalog.getHesLozinke()))
        {
            if (nalog.getBrNeuspjesnihPokusaja() != 0 || nalog.getVrijemeZakljucavanja() != 0)
            {
                nalog.setBrNeuspjesnihPokusaja(0);
                nalog.setVrijemeZakljucavanja(0);
                azurirajStanjePrijave(putanja, nalog.getKorisnickoIme(), 0, 0);
            }

            std::cout << "Uspješna prijava.\n";
            unos::pauziraj();
            unos::ocistiEkran();
            return nalog;
        }

        std::size_t noviBrojPokusaja = nalog.getBrNeuspjesnihPokusaja() + 1;
        if (noviBrojPokusaja >= MAX_NEUSPJESNIH_POKUSAJA)
        {
            std::time_t zakljucanDo =
                vrijeme::trenutnoVrijeme() + TRAJANJE_ZAKLJUCAVANJA_SEKUNDI;
            azurirajStanjePrijave(putanja, nalog.getKorisnickoIme(), noviBrojPokusaja, zakljucanDo);
            std::cout << "Greška: pogrešna lozinka. Nalog je privremeno zaključan na 5 minuta.\n";
        }
        else
        {
            azurirajStanjePrijave(putanja, nalog.getKorisnickoIme(), noviBrojPokusaja, 0);
            std::cout << "Greška: pogrešna lozinka. Preostalo pokušaja: "
                      << (MAX_NEUSPJESNIH_POKUSAJA - noviBrojPokusaja) << ".\n";
        }
    }
}

void UpravljanjeNalozima::upravljajNalozimaZaposlenih(
    KorisnickiNalog& prijavljeniNalog,
    const std::filesystem::path& putanjaNalozi,
    const std::filesystem::path& putanjaZaposleni)
{
    UpravljanjeZaposlenima::prikaziMeniUpravljanjaNalozima(
        prijavljeniNalog,
        putanjaNalozi,
        putanjaZaposleni);
}
