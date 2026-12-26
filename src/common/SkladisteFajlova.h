#pragma once

#include <filesystem>
#include <functional>
#include <string>
#include <vector>

class SkladisteFajlova
{
private:
    static std::vector<std::string> procitajRedoveBezZakljucavanja(const std::filesystem::path& putanjaFajla);
    static void upisiRedoveAtomicnoBezZakljucavanja(const std::filesystem::path& putanjaFajla,
                                                    const std::vector<std::string>& redovi);

public:
    static std::vector<std::string> procitajRedove(const std::filesystem::path& putanjaFajla);
    static void upisiRedove(const std::filesystem::path& putanjaFajla,
                            const std::vector<std::string>& redovi);
    static void izmijeniRedove(const std::filesystem::path& putanjaFajla,
                               const std::function<void(std::vector<std::string>&)>& izmjena);
};