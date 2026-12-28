#include "Racun.h"
#include "Vrijeme.h"

#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iterator>
#include <set>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace
{
    using FontPodaci = std::vector<unsigned char>;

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

    std::uint16_t procitajU16(const FontPodaci& podaci, std::size_t pozicija)
    {
        if (pozicija + 2 > podaci.size())
        {
            throw std::runtime_error("Neispravan TTF font.");
        }
        return static_cast<std::uint16_t>(
            (static_cast<std::uint16_t>(podaci[pozicija]) << 8) |
            static_cast<std::uint16_t>(podaci[pozicija + 1]));
    }

    std::uint32_t procitajU32(const FontPodaci& podaci, std::size_t pozicija)
    {
        if (pozicija + 4 > podaci.size())
        {
            throw std::runtime_error("Neispravan TTF font.");
        }
        return (static_cast<std::uint32_t>(podaci[pozicija]) << 24) |
               (static_cast<std::uint32_t>(podaci[pozicija + 1]) << 16) |
               (static_cast<std::uint32_t>(podaci[pozicija + 2]) << 8) |
               static_cast<std::uint32_t>(podaci[pozicija + 3]);
    }

    std::uint32_t pronadjiTabelu(const FontPodaci& font, const std::string& naziv)
    {
        const std::uint16_t brojTabela = procitajU16(font, 4);
        for (std::uint16_t i = 0; i < brojTabela; ++i)
        {
            const std::size_t unos = 12 + static_cast<std::size_t>(i) * 16;
            if (unos + 16 > font.size())
            {
                break;
            }
            std::string tag(font.begin() + static_cast<std::ptrdiff_t>(unos),
                            font.begin() + static_cast<std::ptrdiff_t>(unos + 4));
            if (tag == naziv)
            {
                return procitajU32(font, unos + 8);
            }
        }
        return 0;
    }

    FontPodaci ucitajFont()
    {
        const std::vector<std::filesystem::path> kandidati = {
            "C:/Windows/Fonts/arial.ttf",
            "C:/Windows/Fonts/segoeui.ttf",
            "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
            "/usr/share/fonts/truetype/liberation2/LiberationSans-Regular.ttf",
            "/System/Library/Fonts/Supplemental/Arial.ttf"
        };

        for (const std::filesystem::path& putanja : kandidati)
        {
            std::error_code ec;
            if (!std::filesystem::is_regular_file(putanja, ec) || ec)
            {
                continue;
            }

            std::ifstream ulaz(putanja, std::ios::binary);
            if (!ulaz.is_open())
            {
                continue;
            }
            FontPodaci font(
                (std::istreambuf_iterator<char>(ulaz)),
                std::istreambuf_iterator<char>());
            if (font.size() < 12)
            {
                continue;
            }

            const std::uint32_t os2 = pronadjiTabelu(font, "OS/2");
            if (os2 != 0 && (procitajU16(font, os2 + 8) & 0x0002) != 0)
            {
                throw std::runtime_error("Font zabranjuje ugrađivanje u PDF račun.");
            }
            return font;
        }

        throw std::runtime_error("Nije pronađen TTF font za generisanje PDF računa.");
    }

    std::uint32_t pronadjiCmap(const FontPodaci& font)
    {
        const std::uint32_t tabela = pronadjiTabelu(font, "cmap");
        if (tabela == 0)
        {
            throw std::runtime_error("TTF font nema cmap tabelu.");
        }

        const std::uint16_t brojZapisa = procitajU16(font, tabela + 2);
        for (std::uint16_t i = 0; i < brojZapisa; ++i)
        {
            const std::size_t zapis = tabela + 4 + static_cast<std::size_t>(i) * 8;
            const std::uint16_t platforma = procitajU16(font, zapis);
            const std::uint16_t kodiranje = procitajU16(font, zapis + 2);
            const std::uint32_t pomak = procitajU32(font, zapis + 4);
            const std::uint32_t podtabela = tabela + pomak;
            if ((platforma == 3 && (kodiranje == 1 || kodiranje == 10)) ||
                platforma == 0)
            {
                if (procitajU16(font, podtabela) == 4)
                {
                    return podtabela;
                }
            }
        }

        throw std::runtime_error("TTF font nema podržanu Unicode cmap tabelu.");
    }

    std::uint16_t pronadjiGlyph(
        const FontPodaci& font,
        std::uint32_t cmap,
        std::uint16_t znak)
    {
        const std::uint16_t brojSegmenata = procitajU16(font, cmap + 6) / 2;
        const std::size_t krajSegmenta = cmap + 14;
        const std::size_t pocetakSegmenta =
            krajSegmenta + static_cast<std::size_t>(brojSegmenata) * 2 + 2;
        const std::size_t deltaSegmenta =
            pocetakSegmenta + static_cast<std::size_t>(brojSegmenata) * 2;
        const std::size_t opsegSegmenta =
            deltaSegmenta + static_cast<std::size_t>(brojSegmenata) * 2;

        for (std::uint16_t i = 0; i < brojSegmenata; ++i)
        {
            const std::uint16_t kraj = procitajU16(font, krajSegmenta + 2 * i);
            const std::uint16_t pocetak = procitajU16(font, pocetakSegmenta + 2 * i);
            if (znak < pocetak || znak > kraj)
            {
                continue;
            }

            const std::int16_t delta = static_cast<std::int16_t>(
                procitajU16(font, deltaSegmenta + 2 * i));
            const std::uint16_t opseg = procitajU16(font, opsegSegmenta + 2 * i);
            if (opseg == 0)
            {
                return static_cast<std::uint16_t>(znak + delta);
            }

            const std::size_t lokacijaGlypha =
                opsegSegmenta + 2 * i + opseg +
                static_cast<std::size_t>(znak - pocetak) * 2;
            const std::uint16_t glyph = procitajU16(font, lokacijaGlypha);
            return glyph == 0 ? 0 : static_cast<std::uint16_t>(glyph + delta);
        }
        return 0;
    }

    int pronadjiSirinuGlypha(const FontPodaci& font, std::uint16_t glyph)
    {
        const std::uint32_t head = pronadjiTabelu(font, "head");
        const std::uint32_t hhea = pronadjiTabelu(font, "hhea");
        const std::uint32_t hmtx = pronadjiTabelu(font, "hmtx");
        const std::uint32_t maxp = pronadjiTabelu(font, "maxp");
        if (head == 0 || hhea == 0 || hmtx == 0 || maxp == 0)
        {
            throw std::runtime_error("TTF font nema potrebne tabele širina znakova.");
        }

        const std::uint16_t jedinicePoEmu = procitajU16(font, head + 18);
        const std::uint16_t brojMjera = procitajU16(font, hhea + 34);
        const std::uint16_t brojGlyphova = procitajU16(font, maxp + 4);
        if (jedinicePoEmu == 0 || brojMjera == 0 || glyph >= brojGlyphova)
        {
            throw std::runtime_error("Neispravne širine znakova u TTF fontu.");
        }

        const std::uint16_t mjeraGlypha = glyph < brojMjera
            ? glyph
            : static_cast<std::uint16_t>(brojMjera - 1);
        const std::uint16_t sirina = procitajU16(
            font,
            hmtx + static_cast<std::size_t>(mjeraGlypha) * 4);
        return static_cast<int>(
            (static_cast<std::uint32_t>(sirina) * 1000 + jedinicePoEmu / 2) /
            jedinicePoEmu);
    }

    std::vector<std::uint32_t> dekodirajUtf8(const std::string& tekst)
    {
        std::vector<std::uint32_t> znakovi;
        for (std::size_t i = 0; i < tekst.size();)
        {
            const unsigned char prvi = static_cast<unsigned char>(tekst[i]);
            std::uint32_t znak = 0;
            std::size_t duzina = 0;
            if (prvi < 0x80)
            {
                znak = prvi;
                duzina = 1;
            }
            else if ((prvi & 0xE0) == 0xC0)
            {
                znak = prvi & 0x1F;
                duzina = 2;
            }
            else if ((prvi & 0xF0) == 0xE0)
            {
                znak = prvi & 0x0F;
                duzina = 3;
            }
            else if ((prvi & 0xF8) == 0xF0)
            {
                znak = prvi & 0x07;
                duzina = 4;
            }
            else
            {
                throw std::invalid_argument("Tekst računa nije validan UTF-8.");
            }

            if (i + duzina > tekst.size())
            {
                throw std::invalid_argument("Tekst računa nije validan UTF-8.");
            }
            for (std::size_t j = 1; j < duzina; ++j)
            {
                const unsigned char nastavak = static_cast<unsigned char>(tekst[i + j]);
                if ((nastavak & 0xC0) != 0x80)
                {
                    throw std::invalid_argument("Tekst računa nije validan UTF-8.");
                }
                znak = (znak << 6) | (nastavak & 0x3F);
            }
            if (znak > 0xFFFF || (znak >= 0xD800 && znak <= 0xDFFF))
            {
                throw std::invalid_argument("PDF račun podržava Unicode znakove iz osnovnog plana.");
            }
            znakovi.push_back(znak);
            i += duzina;
        }
        return znakovi;
    }

    std::string hexTekst(const std::string& utf8)
    {
        std::ostringstream tok;
        tok << std::uppercase << std::hex << std::setfill('0');
        for (std::uint32_t znak : dekodirajUtf8(utf8))
        {
            tok << std::setw(4) << znak;
        }
        return tok.str();
    }

    std::string napraviToUnicode(const std::set<std::uint16_t>& znakovi)
    {
        std::ostringstream cmap;
        cmap << "/CIDInit /ProcSet findresource begin\n"
             << "12 dict begin\nbegincmap\n"
             << "/CIDSystemInfo << /Registry (Adobe) /Ordering (UCS) /Supplement 0 >> def\n"
             << "/CMapName /Adobe-Identity-UCS def\n/CMapType 2 def\n"
             << "1 begincodespacerange\n<0000> <FFFF>\nendcodespacerange\n";

        auto it = znakovi.begin();
        while (it != znakovi.end())
        {
            std::vector<std::uint16_t> grupa;
            for (int i = 0; i < 100 && it != znakovi.end(); ++i, ++it)
            {
                grupa.push_back(*it);
            }
            cmap << grupa.size() << " beginbfchar\n";
            for (std::uint16_t znak : grupa)
            {
                cmap << '<' << std::setw(4) << std::setfill('0') << std::hex
                     << std::uppercase << znak << "> <"
                     << std::setw(4) << znak << ">\n";
            }
            cmap << std::dec << "endbfchar\n";
        }
        cmap << "endcmap\nCMapName currentdict /CMap defineresource pop\nend\nend\n";
        return cmap.str();
    }

    std::string napraviPdf(
        const Uplata& uplata,
        const Clan& clan,
        const Clanarina& clanarina)
    {
        const std::vector<std::string> redovi = {
            "Račun uplate",
            "Broj računa: " + std::to_string(uplata.getId()),
            "Datum i vrijeme: " + vrijeme::formatirajVrijeme(uplata.getVrijeme()),
            "Član: " + clan.getIme() + " " + clan.getPrezime(),
            "Broj kartice: " + clan.getBrojKartice(),
            "Paket: " + clanarina.getNazivPaketa(),
            "Opis: " + uplata.getOpis(),
            "Iznos: " + formatirajIznos(uplata.getIznos())
        };

        std::set<std::uint16_t> znakovi;
        std::ostringstream sadrzaj;
        sadrzaj << "BT\n/F1 12 Tf\n72 740 Td\n18 TL\n";
        for (std::size_t i = 0; i < redovi.size(); ++i)
        {
            const std::vector<std::uint32_t> dekodirani = dekodirajUtf8(redovi[i]);
            for (std::uint32_t znak : dekodirani)
            {
                znakovi.insert(static_cast<std::uint16_t>(znak));
            }
            sadrzaj << '<' << hexTekst(redovi[i]) << "> Tj\n";
            if (i + 1 < redovi.size())
            {
                sadrzaj << "T*\n";
            }
        }
        sadrzaj << "ET\n";

        const FontPodaci font = ucitajFont();
        const std::uint32_t cmap = pronadjiCmap(font);
        std::string cidToGlyph(65536 * 2, '\0');
        std::ostringstream sirineGlyphova;
        sirineGlyphova << "/W [";
        for (std::uint16_t znak : znakovi)
        {
            const std::uint16_t glyph = pronadjiGlyph(font, cmap, znak);
            if (glyph == 0 && znak != 0)
            {
                throw std::runtime_error("Font nema znak potreban za PDF račun.");
            }
            const std::size_t pozicija = static_cast<std::size_t>(znak) * 2;
            cidToGlyph[pozicija] = static_cast<char>((glyph >> 8) & 0xFF);
            cidToGlyph[pozicija + 1] = static_cast<char>(glyph & 0xFF);
            sirineGlyphova << znak << " [" << pronadjiSirinuGlypha(font, glyph) << "] ";
        }
        sirineGlyphova << "]";

        const std::string toUnicode = napraviToUnicode(znakovi);
        const std::string sadrzajTeksta = sadrzaj.str();
        std::vector<std::string> objekti(11);
        objekti[1] = "<< /Type /Catalog /Pages 2 0 R >>";
        objekti[2] = "<< /Type /Pages /Kids [3 0 R] /Count 1 >>";
        objekti[3] = "<< /Type /Page /Parent 2 0 R /MediaBox [0 0 595 842] "
                     "/Resources << /Font << /F1 5 0 R >> >> /Contents 4 0 R >>";
        objekti[4] = "<< /Length " + std::to_string(sadrzajTeksta.size()) +
                     " >>\nstream\n" + sadrzajTeksta + "endstream";
        objekti[5] = "<< /Type /Font /Subtype /Type0 /BaseFont /EmbeddedSans "
                     "/Encoding /Identity-H /DescendantFonts [6 0 R] /ToUnicode 10 0 R >>";
        objekti[6] = "<< /Type /Font /Subtype /CIDFontType2 /BaseFont /EmbeddedSans "
                     "/CIDSystemInfo << /Registry (Adobe) /Ordering (Identity) /Supplement 0 >> "
                     "/FontDescriptor 7 0 R /DW 600 " + sirineGlyphova.str() +
                     " /CIDToGIDMap 8 0 R >>";
        objekti[7] = "<< /Type /FontDescriptor /FontName /EmbeddedSans /Flags 32 "
                     "/FontBBox [-1000 -500 2000 1500] /ItalicAngle 0 /Ascent 1000 "
                     "/Descent -300 /CapHeight 700 /StemV 80 /FontFile2 9 0 R >>";
        objekti[8] = "<< /Length " + std::to_string(cidToGlyph.size()) +
                     " >>\nstream\n" + cidToGlyph + "\nendstream";
        objekti[9] = "<< /Length " + std::to_string(font.size()) +
                     " /Length1 " + std::to_string(font.size()) +
                     " >>\nstream\n" +
                     std::string(font.begin(), font.end()) + "\nendstream";
        objekti[10] = "<< /Length " + std::to_string(toUnicode.size()) +
                      " >>\nstream\n" + toUnicode + "endstream";

        std::string pdf = "%PDF-1.7\n%\xE2\xE3\xCF\xD3\n";
        std::vector<std::size_t> pomaci(objekti.size(), 0);
        for (std::size_t i = 1; i < objekti.size(); ++i)
        {
            pomaci[i] = pdf.size();
            pdf += std::to_string(i) + " 0 obj\n" + objekti[i] + "\nendobj\n";
        }

        const std::size_t xrefPozicija = pdf.size();
        pdf += "xref\n0 " + std::to_string(objekti.size()) + "\n";
        pdf += "0000000000 65535 f \n";
        for (std::size_t i = 1; i < pomaci.size(); ++i)
        {
            std::ostringstream unos;
            unos << std::setw(10) << std::setfill('0') << pomaci[i] << " 00000 n \n";
            pdf += unos.str();
        }
        pdf += "trailer\n<< /Size " + std::to_string(objekti.size()) +
               " /Root 1 0 R >>\nstartxref\n" +
               std::to_string(xrefPozicija) + "\n%%EOF\n";
        return pdf;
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

        izlaz << "Račun uplate\n"
              << "Broj računa: " << uplata.getId() << "\n"
              << "Datum i vrijeme: " << vrijeme::formatirajVrijeme(uplata.getVrijeme()) << "\n"
              << "Član: " << clan.getIme() << " " << clan.getPrezime() << "\n"
              << "Broj kartice: " << clan.getBrojKartice() << "\n"
              << "Paket: " << clanarina.getNazivPaketa() << "\n"
              << "Opis: " << uplata.getOpis() << "\n"
              << "Iznos: " << formatirajIznos(uplata.getIznos()) << "\n";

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
    const std::filesystem::path direktorijum = "data/racuni";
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
        std::string pdf;
        try
        {
            pdf = napraviPdf(uplata, clan, clanarina);
        }
        catch (const std::exception&)
        {
            return false;
        }
        std::ofstream izlaz(izgenerisanaPutanja, std::ios::out | std::ios::trunc | std::ios::binary);
        if (!izlaz.is_open())
        {
            return false;
        }
        izlaz.write(pdf.data(), static_cast<std::streamsize>(pdf.size()));
        izlaz.flush();
        izlaz.close();
        return static_cast<bool>(izlaz);
    }
    return false;
}
