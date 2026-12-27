#include "Racun.h"
#include "Vrijeme.h"

#include <fstream>
#include <iomanip>
#include <sstream>
#include <system_error>
#include <vector>

namespace
{
    std::string nazivFajla(const Uplata& uplata, const std::string& format)
    {
        return "racun-" + std::to_string(uplata.getId()) + "." + format;
    }

    std::string formatirajIznos(double iznos)
    {
        std::ostringstream tok;
        tok << std::fixed << std::setprecision(2) << iznos << " KM";
        return tok.str();
    }

    std::string izbjegniZagrade(const std::string& tekst)
    {
        std::string rezultat;
        for (char znak : tekst)
        {
            if (znak == '(' || znak == ')' || znak == '\\')
            {
                rezultat += '\\';
            }
            rezultat += znak;
        }
        return rezultat;
    }

    bool generisiTxt(const Uplata& uplata,
                     const Clan& clan,
                     const Clanarina& clanarina,
                     const std::filesystem::path& putanja)
    {
        std::ofstream izlaz(putanja, std::ios::out | std::ios::trunc | std::ios::binary);
        if (!izlaz.is_open())
        {
            return false;
        }

        izlaz << "RACUN UPLATE\n"
              << "Broj racuna: " << uplata.getId() << "\n"
              << "Datum i vrijeme: " << vrijeme::formatirajVrijeme(uplata.getVrijeme()) << "\n"
              << "Clan: " << clan.getIme() << " " << clan.getPrezime() << "\n"
              << "Broj kartice: " << clan.getBrojKartice() << "\n"
              << "Paket: " << clanarina.getNazivPaketa() << "\n"
              << "Opis: " << uplata.getOpis() << "\n"
              << "Iznos: " << formatirajIznos(uplata.getIznos()) << "\n";

        izlaz.flush();
        izlaz.close();
        return static_cast<bool>(izlaz);
    }

    std::string pdfIzraz(const std::string& tekst)
    {
        return "(" + izbjegniZagrade(tekst) + ") Tj";
    }

    bool generisiPdf(const Uplata& uplata,
                     const Clan& clan,
                     const Clanarina& clanarina,
                     const std::filesystem::path& putanja)
    {
        std::vector<std::string> redovi = {
            "RACUN UPLATE",
            "Broj racuna: " + std::to_string(uplata.getId()),
            "Datum i vrijeme: " + vrijeme::formatirajVrijeme(uplata.getVrijeme()),
            "Clan: " + clan.getIme() + " " + clan.getPrezime(),
            "Broj kartice: " + clan.getBrojKartice(),
            "Paket: " + clanarina.getNazivPaketa(),
            "Opis: " + uplata.getOpis(),
            "Iznos: " + formatirajIznos(uplata.getIznos())
        };

        std::ostringstream sadrzaj;
        sadrzaj << "BT\n/F1 12 Tf\n72 740 Td\n";
        sadrzaj << "18 TL\n";
        for (std::size_t i = 0; i < redovi.size(); ++i)
        {
            sadrzaj << pdfIzraz(redovi[i]) << "\n";
            if (i + 1 < redovi.size())
            {
                sadrzaj << "T*\n";
            }
        }
        sadrzaj << "ET\n";

        std::string tekstSadrzaja = sadrzaj.str();
        std::vector<long> offsets(6, 0);
        std::ostringstream praviPdf;
        praviPdf << "%PDF-1.4\n";
        offsets[1] = static_cast<long>(praviPdf.str().size());
        praviPdf << "1 0 obj\n<< /Type /Catalog /Pages 2 0 R >>\nendobj\n";
        offsets[2] = static_cast<long>(praviPdf.str().size());
        praviPdf << "2 0 obj\n<< /Type /Pages /Kids [3 0 R] /Count 1 >>\nendobj\n";
        offsets[3] = static_cast<long>(praviPdf.str().size());
        praviPdf << "3 0 obj\n<< /Type /Page /Parent 2 0 R /MediaBox [0 0 595 842] "
                    "/Resources << /Font << /F1 5 0 R >> >> /Contents 4 0 R >>\nendobj\n";
        offsets[4] = static_cast<long>(praviPdf.str().size());
        praviPdf << "4 0 obj\n<< /Length " << tekstSadrzaja.size() << " >>\nstream\n"
                 << tekstSadrzaja << "endstream\nendobj\n";
        offsets[5] = static_cast<long>(praviPdf.str().size());
        praviPdf << "5 0 obj\n<< /Type /Font /Subtype /Type1 /BaseFont /Helvetica >>\nendobj\n";

        offsets[0] = static_cast<long>(praviPdf.str().size());
        praviPdf << "xref\n0 6\n";
        praviPdf << "0000000000 65535 f \n";
        for (int i = 1; i <= 5; ++i)
        {
            praviPdf << std::setw(10) << std::setfill('0') << offsets[i] << " 00000 n \n";
        }
        praviPdf << "trailer\n<< /Size 6 /Root 1 0 R >>\n";
        praviPdf << "startxref\n" << offsets[0] << "\n%%EOF\n";

        std::ofstream izlaz(putanja, std::ios::out | std::ios::trunc | std::ios::binary);
        if (!izlaz.is_open())
        {
            return false;
        }
        izlaz << praviPdf.str();
        izlaz.flush();
        izlaz.close();
        return static_cast<bool>(izlaz);
    }
}

bool Racun::generisi(
    const Uplata& uplata,
    const Clan& clan,
    const Clanarina& clanarina,
    const std::string& format,
    std::filesystem::path& izgenerisanaPutanja)
{
    std::filesystem::path direktorijum = "data/racuni";
    std::error_code ec;
    std::filesystem::create_directories(direktorijum, ec);
    if (ec)
    {
        return false;
    }

    if (format == "txt")
    {
        izgenerisanaPutanja = direktorijum / nazivFajla(uplata, "txt");
        return generisiTxt(uplata, clan, clanarina, izgenerisanaPutanja);
    }
    if (format == "pdf")
    {
        izgenerisanaPutanja = direktorijum / nazivFajla(uplata, "pdf");
        return generisiPdf(uplata, clan, clanarina, izgenerisanaPutanja);
    }
    return false;
}
