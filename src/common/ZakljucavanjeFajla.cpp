#include "ZakljucavanjeFajla.h"

#include <chrono>
#include <stdexcept>
#include <string>
#include <system_error>
#include <thread>

std::filesystem::path ZakljucavanjeFajla::napraviPutanjuSaSufiksom(const std::filesystem::path& osnovnaPutanja,
                                                                   const char* sufiks)
{
    std::filesystem::path putanja = osnovnaPutanja;
    putanja += sufiks;
    return putanja;
}

bool ZakljucavanjeFajla::jeStariLock(const std::filesystem::path& putanja, int stariLockSek)
{
    std::error_code ec;
    if (!std::filesystem::exists(putanja, ec) || ec)
    {
        return false;
    }

    const std::filesystem::file_time_type zadnjaIzmjena = std::filesystem::last_write_time(putanja, ec);
    if (ec)
    {
        return false;
    }

    const std::filesystem::file_time_type sada = std::filesystem::file_time_type::clock::now();
    return (sada - zadnjaIzmjena) > std::chrono::seconds(stariLockSek);
}

ZakljucavanjeFajla::ZakljucavanjeFajla(const std::filesystem::path& ciljniFajl,
                                       int vrijemeCekanjaMs,
                                       int stariLockSek)
    : direktorijumZakljucavanja(napraviPutanjuSaSufiksom(ciljniFajl, ".lock")),
      direktorijumCiscenja(napraviPutanjuSaSufiksom(ciljniFajl, ".ciscenje.lock")),
      zakljucano(false)
{
    if (vrijemeCekanjaMs < 0)
    {
        throw std::invalid_argument("Vrijeme čekanja za zaključavanje ne može biti negativno.");
    }

    if (stariLockSek <= 0)
    {
        throw std::invalid_argument("Starost zaglavljenog zaključavanja mora biti veća od nule.");
    }

    if (ciljniFajl.has_parent_path())
    {
        std::error_code dirEc;
        std::filesystem::create_directories(ciljniFajl.parent_path(), dirEc);
        if (dirEc)
        {
            throw std::runtime_error("Greška pri kreiranju direktorijuma za zaključavanje: " +
                                     ciljniFajl.parent_path().string() + " (" + dirEc.message() + ")");
        }
    }

    const std::chrono::steady_clock::time_point pocetak = std::chrono::steady_clock::now();

    while (true)
    {
        std::error_code ec;
        if (std::filesystem::create_directory(this->direktorijumZakljucavanja, ec))
        {
            this->zakljucano = true;
            return;
        }

        if (ec && ec != std::errc::file_exists)
        {
            throw std::runtime_error("Greška pri zaključavanju fajla: " + ciljniFajl.string() +
                                     " (" + ec.message() + ")");
        }

        // Sigurno uklanjanje zaglavljenog lock-a uz pomoćni lock
        if (jeStariLock(this->direktorijumZakljucavanja, stariLockSek))
        {
            std::error_code ciscenjeEc;
            if (std::filesystem::create_directory(this->direktorijumCiscenja, ciscenjeEc))
            {
                if (jeStariLock(this->direktorijumZakljucavanja, stariLockSek))
                {
                    std::error_code ukloniEc;
                    std::filesystem::remove(this->direktorijumZakljucavanja, ukloniEc);
                }

                std::error_code ukloniCiscenjeEc;
                std::filesystem::remove(this->direktorijumCiscenja, ukloniCiscenjeEc);
                continue;
            }

            if (jeStariLock(this->direktorijumCiscenja, stariLockSek))
            {
                std::error_code ukloniCiscenjeEc;
                std::filesystem::remove(this->direktorijumCiscenja, ukloniCiscenjeEc);
            }
        }

        const std::chrono::milliseconds::rep proteklo = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - pocetak).count();

        if (proteklo >= static_cast<std::chrono::milliseconds::rep>(vrijemeCekanjaMs))
        {
            throw std::runtime_error("Nije moguće zaključati fajl (isteklo vrijeme čekanja): " +
                                     ciljniFajl.string());
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(15));
    }
}

ZakljucavanjeFajla::~ZakljucavanjeFajla()
{
    this->otkljucaj();
}

void ZakljucavanjeFajla::otkljucaj()
{
    if (this->zakljucano)
    {
        std::error_code ec;
        std::filesystem::remove(this->direktorijumZakljucavanja, ec);
        this->zakljucano = false;
    }
}

bool ZakljucavanjeFajla::jeZakljucano() const
{
    return this->zakljucano;
}