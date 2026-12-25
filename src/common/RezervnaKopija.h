#pragma once

#include <filesystem>
#include <string>

class RezervnaKopija
{
private:
    static std::string trenutnaOznakaVremena();
    static std::filesystem::path normalizujDirektorijum(const std::filesystem::path& putanja);
    static bool jePodputanja(const std::filesystem::path& osnova, const std::filesystem::path& kandidat);
    static bool jePrivremenaIliZakljucanaStavka(const std::filesystem::path& putanja);
    static bool jeDuzaPutanja(const std::filesystem::path& prva, const std::filesystem::path& druga);
    static void kopirajFajlAtomicno(const std::filesystem::path& izvor,
                                    const std::filesystem::path& odrediste);

public:
    static std::filesystem::path napraviKopiju(const std::filesystem::path& direktorijumPodataka,
                                               const std::filesystem::path& direktorijumKopija);
    static void vratiIzKopije(const std::filesystem::path& direktorijumKopije,
                              const std::filesystem::path& direktorijumPodataka);
};