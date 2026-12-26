#include "RezervnaKopija.h"
#include "ZakljucavanjeFajla.h"

#include <algorithm>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <system_error>
#include <vector>

std::string RezervnaKopija::trenutnaOznakaVremena()
{
    const std::chrono::system_clock::time_point sada = std::chrono::system_clock::now();
    const std::time_t vrijeme = std::chrono::system_clock::to_time_t(sada);
    std::tm tmBafer{};

#ifdef _WIN32
    if (localtime_s(&tmBafer, &vrijeme) != 0)
    {
        throw std::runtime_error("Greška pri dobavljanju lokalnog vremena.");
    }
#else
    if (localtime_r(&vrijeme, &tmBafer) == nullptr)
    {
        throw std::runtime_error("Greška pri dobavljanju lokalnog vremena.");
    }
#endif

    std::ostringstream oss;
    oss << std::put_time(&tmBafer, "%Y-%m-%d_%H-%M-%S");
    return oss.str();
}

std::filesystem::path RezervnaKopija::normalizujDirektorijum(const std::filesystem::path& putanja)
{
    std::filesystem::path rezultat = putanja.lexically_normal();
    if (rezultat.has_relative_path() && rezultat.filename().empty())
    {
        rezultat = rezultat.parent_path();
    }
    return rezultat;
}

bool RezervnaKopija::jePodputanja(const std::filesystem::path& osnova,
                                  const std::filesystem::path& kandidat)
{
    const std::filesystem::path normOsnova = normalizujDirektorijum(std::filesystem::weakly_canonical(osnova));
    const std::filesystem::path normKandidat = normalizujDirektorijum(std::filesystem::weakly_canonical(kandidat));

    std::filesystem::path::const_iterator itOsnova = normOsnova.begin();
    std::filesystem::path::const_iterator itKandidat = normKandidat.begin();

    for (; itOsnova != normOsnova.end(); ++itOsnova, ++itKandidat)
    {
        if (itKandidat == normKandidat.end() || *itOsnova != *itKandidat)
        {
            return false;
        }
    }

    return true;
}

bool RezervnaKopija::jePrivremenaIliZakljucanaStavka(const std::filesystem::path& putanja)
{
    const std::filesystem::path ekstenzija = putanja.extension();
    const std::filesystem::path naziv = putanja.filename();
    return ekstenzija == ".lock" || ekstenzija == ".tmp" || naziv == ".lock" || naziv == ".tmp";
}

bool RezervnaKopija::jeDuzaPutanja(const std::filesystem::path& prva,
                                   const std::filesystem::path& druga)
{
    return prva.native().size() > druga.native().size();
}

void RezervnaKopija::kopirajFajlAtomicno(const std::filesystem::path& izvor,
                                         const std::filesystem::path& odrediste)
{
    if (odrediste.has_parent_path())
    {
        std::error_code dirEc;
        std::filesystem::create_directories(odrediste.parent_path(), dirEc);
        if (dirEc)
        {
            throw std::runtime_error("Greška pri kreiranju direktorijuma: " +
                                     odrediste.parent_path().string() + " (" + dirEc.message() + ")");
        }
    }

    std::filesystem::path privremenaPutanja = odrediste;
    privremenaPutanja += ".tmp";

    std::error_code copyEc;
    std::filesystem::copy_file(izvor, privremenaPutanja,
                               std::filesystem::copy_options::overwrite_existing, copyEc);
    if (copyEc)
    {
        std::error_code ukloniEc;
        std::filesystem::remove(privremenaPutanja, ukloniEc);
        throw std::runtime_error("Greška pri kopiranju fajla: " + izvor.string() +
                                 " (" + copyEc.message() + ")");
    }

    std::error_code renameEc;
    std::filesystem::rename(privremenaPutanja, odrediste, renameEc);
    if (renameEc)
    {
        std::error_code ukloniEc;
        std::filesystem::remove(privremenaPutanja, ukloniEc);
        throw std::runtime_error("Greška pri zamjeni fajla: " + odrediste.string() +
                                 " (" + renameEc.message() + ")");
    }
}

std::filesystem::path RezervnaKopija::napraviKopiju(const std::filesystem::path& direktorijumPodataka,
                                                    const std::filesystem::path& direktorijumKopija)
{
    const std::filesystem::path podaci = normalizujDirektorijum(direktorijumPodataka);
    const std::filesystem::path kopije = normalizujDirektorijum(direktorijumKopija);

    if (!std::filesystem::exists(podaci) || !std::filesystem::is_directory(podaci))
    {
        throw std::runtime_error("Direktorijum sa podacima ne postoji: " + podaci.string());
    }

    if (jePodputanja(podaci, kopije))
    {
        throw std::runtime_error("Direktorijum za rezervne kopije ne smije biti unutar direktorijuma sa podacima.");
    }

    std::filesystem::create_directories(kopije);

    // Globalni lock za backup + zaključavanje svih fajlova u istom redoslijedu
    ZakljucavanjeFajla globalniLock(podaci / ".rezervna_kopija");

    std::vector<std::filesystem::path> relativniFajlovi;
    std::vector<std::filesystem::path> relativniDirektorijumi;

    std::error_code iterEc;
    for (std::filesystem::recursive_directory_iterator it(podaci, iterEc), kraj;
         it != kraj;
         it.increment(iterEc))
    {
        if (iterEc)
        {
            throw std::runtime_error("Greška pri obilasku direktorijuma sa podacima: " + iterEc.message());
        }

        const std::filesystem::path trenutnaPutanja = it->path();
        if (jePrivremenaIliZakljucanaStavka(trenutnaPutanja))
        {
            it.disable_recursion_pending();
            continue;
        }

        std::error_code statusEc;
        if (it->is_directory(statusEc) && !statusEc)
        {
            relativniDirektorijumi.push_back(std::filesystem::relative(trenutnaPutanja, podaci));
        }
        else if (it->is_regular_file(statusEc) && !statusEc)
        {
            relativniFajlovi.push_back(std::filesystem::relative(trenutnaPutanja, podaci));
        }
    }

    std::sort(relativniFajlovi.begin(), relativniFajlovi.end());

    std::vector<std::unique_ptr<ZakljucavanjeFajla>> zakljucavanjaFajlova;
    zakljucavanjaFajlova.reserve(relativniFajlovi.size());
    for (const std::filesystem::path& relPutanja : relativniFajlovi)
    {
        zakljucavanjaFajlova.push_back(std::make_unique<ZakljucavanjeFajla>(podaci / relPutanja));
    }

    const std::string osnovnoIme = "kopija_" + trenutnaOznakaVremena();
    std::filesystem::path ciljniDirektorijum = kopije / osnovnoIme;
    std::filesystem::path privremeniDirektorijum = ciljniDirektorijum;
    privremeniDirektorijum += ".tmp";

    int redniBroj = 1;
    while (std::filesystem::exists(ciljniDirektorijum) || std::filesystem::exists(privremeniDirektorijum))
    {
        ciljniDirektorijum = kopije / (osnovnoIme + "_" + std::to_string(redniBroj));
        privremeniDirektorijum = ciljniDirektorijum;
        privremeniDirektorijum += ".tmp";
        ++redniBroj;
    }

    try
    {
        std::filesystem::create_directories(privremeniDirektorijum);

        for (const std::filesystem::path& relDir : relativniDirektorijumi)
        {
            std::filesystem::create_directories(privremeniDirektorijum / relDir);
        }

        for (const std::filesystem::path& relFajl : relativniFajlovi)
        {
            const std::filesystem::path izvor = podaci / relFajl;
            if (!std::filesystem::exists(izvor))
            {
                continue;
            }

            const std::filesystem::path odrediste = privremeniDirektorijum / relFajl;
            if (odrediste.has_parent_path())
            {
                std::filesystem::create_directories(odrediste.parent_path());
            }

            std::filesystem::copy_file(izvor, odrediste, std::filesystem::copy_options::overwrite_existing);
        }

        std::filesystem::rename(privremeniDirektorijum, ciljniDirektorijum);
    }
    catch (...)
    {
        std::error_code ukloniEc;
        std::filesystem::remove_all(privremeniDirektorijum, ukloniEc);
        throw;
    }

    return ciljniDirektorijum;
}

void RezervnaKopija::vratiIzKopije(const std::filesystem::path& direktorijumKopije,
                                   const std::filesystem::path& direktorijumPodataka)
{
    const std::filesystem::path kopija = normalizujDirektorijum(direktorijumKopije);
    const std::filesystem::path podaci = normalizujDirektorijum(direktorijumPodataka);

    if (!std::filesystem::exists(kopija) || !std::filesystem::is_directory(kopija))
    {
        throw std::runtime_error("Direktorijum rezervne kopije ne postoji: " + kopija.string());
    }

    std::filesystem::create_directories(podaci);

    if (jePodputanja(podaci, kopija) || jePodputanja(kopija, podaci))
    {
        throw std::runtime_error("Direktorijum rezervne kopije i direktorijum podataka ne smiju se preklapati.");
    }

    ZakljucavanjeFajla globalniLock(podaci / ".rezervna_kopija");

    std::vector<std::filesystem::path> fajloviUKopiji;
    std::vector<std::filesystem::path> direktorijumiUKopiji;

    std::error_code iterKopijaEc;
    for (std::filesystem::recursive_directory_iterator it(kopija, iterKopijaEc), kraj;
         it != kraj;
         it.increment(iterKopijaEc))
    {
        if (iterKopijaEc)
        {
            throw std::runtime_error("Greška pri obilasku rezervne kopije: " + iterKopijaEc.message());
        }

        const std::filesystem::path trenutnaPutanja = it->path();
        if (jePrivremenaIliZakljucanaStavka(trenutnaPutanja))
        {
            it.disable_recursion_pending();
            continue;
        }

        std::error_code statusEc;
        if (it->is_directory(statusEc) && !statusEc)
        {
            direktorijumiUKopiji.push_back(std::filesystem::relative(trenutnaPutanja, kopija));
        }
        else if (it->is_regular_file(statusEc) && !statusEc)
        {
            fajloviUKopiji.push_back(std::filesystem::relative(trenutnaPutanja, kopija));
        }
    }

    std::vector<std::filesystem::path> postojeciFajlovi;

    std::error_code iterPodaciEc;
    for (std::filesystem::recursive_directory_iterator it(podaci, iterPodaciEc), kraj;
         it != kraj;
         it.increment(iterPodaciEc))
    {
        if (iterPodaciEc)
        {
            throw std::runtime_error("Greška pri obilasku direktorijuma sa podacima: " + iterPodaciEc.message());
        }

        const std::filesystem::path trenutnaPutanja = it->path();
        if (jePrivremenaIliZakljucanaStavka(trenutnaPutanja))
        {
            it.disable_recursion_pending();
            continue;
        }

        std::error_code statusEc;
        if (it->is_regular_file(statusEc) && !statusEc)
        {
            postojeciFajlovi.push_back(std::filesystem::relative(trenutnaPutanja, podaci));
        }
    }

    std::sort(fajloviUKopiji.begin(), fajloviUKopiji.end());
    std::sort(postojeciFajlovi.begin(), postojeciFajlovi.end());

    std::vector<std::filesystem::path> sviFajloviZaZakljucavanje;
    sviFajloviZaZakljucavanje.reserve(fajloviUKopiji.size() + postojeciFajlovi.size());

    for (const std::filesystem::path& rel : fajloviUKopiji)
    {
        sviFajloviZaZakljucavanje.push_back((podaci / rel).lexically_normal());
    }
    for (const std::filesystem::path& rel : postojeciFajlovi)
    {
        sviFajloviZaZakljucavanje.push_back((podaci / rel).lexically_normal());
    }

    std::sort(sviFajloviZaZakljucavanje.begin(), sviFajloviZaZakljucavanje.end());
    sviFajloviZaZakljucavanje.erase(
        std::unique(sviFajloviZaZakljucavanje.begin(), sviFajloviZaZakljucavanje.end()),
        sviFajloviZaZakljucavanje.end());

    std::vector<std::unique_ptr<ZakljucavanjeFajla>> zakljucavanjaFajlova;
    zakljucavanjaFajlova.reserve(sviFajloviZaZakljucavanje.size());
    for (const std::filesystem::path& putanjaFajla : sviFajloviZaZakljucavanje)
    {
        zakljucavanjaFajlova.push_back(std::make_unique<ZakljucavanjeFajla>(putanjaFajla));
    }

    for (const std::filesystem::path& relDir : direktorijumiUKopiji)
    {
        std::filesystem::create_directories(podaci / relDir);
    }

    for (const std::filesystem::path& relFajl : fajloviUKopiji)
    {
        kopirajFajlAtomicno(kopija / relFajl, podaci / relFajl);
    }

    // Uklanjanje fajlova koji su nastali nakon pravljenja kopije
    for (const std::filesystem::path& relFajl : postojeciFajlovi)
    {
        if (!std::binary_search(fajloviUKopiji.begin(), fajloviUKopiji.end(), relFajl))
        {
            std::error_code ukloniEc;
            std::filesystem::remove(podaci / relFajl, ukloniEc);
            if (ukloniEc)
            {
                throw std::runtime_error("Greška pri uklanjanju zastarjelog fajla: " +
                                         (podaci / relFajl).string() + " (" + ukloniEc.message() + ")");
            }
        }
    }

    // Oslobodi lock-ove prije uklanjanja praznih poddirektorijuma
    zakljucavanjaFajlova.clear();

    std::vector<std::filesystem::path> poddirektorijumi;
    std::error_code iterBrisanjeEc;
    for (std::filesystem::recursive_directory_iterator it(podaci, iterBrisanjeEc), kraj;
         it != kraj;
         it.increment(iterBrisanjeEc))
    {
        if (iterBrisanjeEc)
        {
            break;
        }

        const std::filesystem::path trenutnaPutanja = it->path();
        if (jePrivremenaIliZakljucanaStavka(trenutnaPutanja))
        {
            it.disable_recursion_pending();
            continue;
        }

        std::error_code statusEc;
        if (it->is_directory(statusEc) && !statusEc)
        {
            poddirektorijumi.push_back(trenutnaPutanja);
        }
    }

    std::sort(poddirektorijumi.begin(), poddirektorijumi.end(), jeDuzaPutanja);

    for (const std::filesystem::path& dir : poddirektorijumi)
    {
        const std::filesystem::path relDir = std::filesystem::relative(dir, podaci);
        if (!std::filesystem::exists(kopija / relDir))
        {
            std::error_code ukloniDirEc;
            std::filesystem::remove(dir, ukloniDirEc);
        }
    }
}