#pragma once

#include <filesystem>

class ZakljucavanjeFajla
{
private:
    std::filesystem::path direktorijumZakljucavanja;
    std::filesystem::path direktorijumCiscenja;
    bool zakljucano;

    static std::filesystem::path napraviPutanjuSaSufiksom(const std::filesystem::path& osnovnaPutanja,
                                                          const char* sufiks);
    static bool jeStariLock(const std::filesystem::path& putanja, int stariLockSek);

public:
    explicit ZakljucavanjeFajla(const std::filesystem::path& ciljniFajl,
                                int vrijemeCekanjaMs = 5000,
                                int stariLockSek = 30);
    ~ZakljucavanjeFajla();

    ZakljucavanjeFajla(const ZakljucavanjeFajla&) = delete;
    ZakljucavanjeFajla& operator=(const ZakljucavanjeFajla&) = delete;

    void otkljucaj();
    bool jeZakljucano() const;
};