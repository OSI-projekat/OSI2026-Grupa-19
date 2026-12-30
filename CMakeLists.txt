cmake_minimum_required(VERSION 3.16)
project(OSI2026_Grupa19 LANGUAGES CXX)

# Jedinstven C++ standard na svim platformama
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Potrebno zbog <thread> u ZakljucavanjeFajla.cpp
find_package(Threads REQUIRED)

# Warning flagovi prilagođeni kompajleru
function(enable_project_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /utf-8)
        target_compile_definitions(${target} PRIVATE _CRT_SECURE_NO_WARNINGS)       
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

add_library(common STATIC
    src/common/Konfiguracija.cpp
    src/common/FormatPodatka.cpp
    src/common/ZakljucavanjeFajla.cpp
    src/common/SkladisteFajlova.cpp
    src/common/RezervnaKopija.cpp
    src/common/Vrijeme.cpp
    src/common/Dogadjaji.cpp
    src/common/Unos.cpp
    src/common/Lozinka.cpp
    src/common/Sha256.cpp
    src/common/KorisnickiNalog.cpp
    src/common/Paket.cpp
    src/common/UpravljanjePaketima.cpp
    src/common/Clanarina.cpp
    src/common/ZamrzavanjeClanarine.cpp
    src/common/Uplata.cpp
    src/common/Racun.cpp
    src/common/UpravljanjeUplatama.cpp
    src/common/Zaposleni.cpp
    src/common/UpravljanjeZaposlenima.cpp
    src/common/Clan.cpp
    src/common/UpravljanjeClanovima.cpp
    src/common/Posjeta.cpp
    src/common/UpravljanjePosjetama.cpp
    src/common/UpravljanjeClanarinama.cpp
    src/common/UpravljanjeNalozima.cpp
    src/common/GrupniTrening.cpp
    src/common/Obavjestenje.cpp
    src/common/PrijavaGrupnog.cpp
    src/common/Prisustvo.cpp
    src/common/ListaCekanja.cpp
    src/common/ZahtjevZamjene.cpp
    src/common/TerminDostupnosti.cpp
    src/common/ZahtjevPersonalnog.cpp
    src/common/UpravljanjeGrupnimTreninzima.cpp
    src/common/UpravljanjePrijavamaGrupnih.cpp
    src/common/UpravljanjePrisustvom.cpp
    src/common/UpravljanjeDostupnoscu.cpp
    src/common/UpravljanjePersonalnim.cpp
    src/common/UpravljanjeZamjenama.cpp
    src/common/OtkazivanjeTreninga.cpp
    src/common/PregledObavjestenja.cpp
    src/common/ZapisNapretka.cpp
    src/common/UpravljanjeNapretkom.cpp
    src/common/UpravljanjeIzvjestajima.cpp
)
target_include_directories(common PUBLIC src/common)
target_link_libraries(common PUBLIC Threads::Threads)
enable_project_warnings(common)

foreach(mod ulaz clanovi zaposleni)
    add_executable(${mod} src/${mod}/main.cpp)
    target_link_libraries(${mod} PRIVATE common)
    enable_project_warnings(${mod})
endforeach()