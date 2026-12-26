#include "FormatPodatka.h"

#include <cstddef>

std::string FormatPodatka::kodirajPolje(const std::string& ulaz)
{
    std::string izlaz;
    izlaz.reserve(ulaz.size());

    for (char c : ulaz)
    {
        if (c == '\\')
        {
            izlaz += "\\\\";
        }
        else if (c == '|')
        {
            izlaz += "\\p";
        }
        else if (c == '\n')
        {
            izlaz += "\\n";
        }
        else if (c == '\r')
        {
            izlaz += "\\r";
        }
        else
        {
            izlaz += c;
        }
    }

    return izlaz;
}

std::string FormatPodatka::dekodirajPolje(const std::string& ulaz)
{
    std::string izlaz;
    izlaz.reserve(ulaz.size());

    for (std::size_t i = 0; i < ulaz.size(); ++i)
    {
        if (ulaz[i] == '\\' && i + 1 < ulaz.size())
        {
            char sljedeci = ulaz[++i];
            if (sljedeci == '\\')
            {
                izlaz += '\\';
            }
            else if (sljedeci == 'p')
            {
                izlaz += '|';
            }
            else if (sljedeci == 'n')
            {
                izlaz += '\n';
            }
            else if (sljedeci == 'r')
            {
                izlaz += '\r';
            }
            else
            {
                izlaz += '\\';
                izlaz += sljedeci;
            }
        }
        else
        {
            izlaz += ulaz[i];
        }
    }

    return izlaz;
}

std::string FormatPodatka::spojiRed(const std::vector<std::string>& polja)
{
    std::string linija;

    for (std::size_t i = 0; i < polja.size(); ++i)
    {
        if (i > 0)
        {
            linija += '|';
        }
        linija += kodirajPolje(polja[i]);
    }

    return linija;
}

std::vector<std::string> FormatPodatka::razdvojiRed(const std::string& linija)
{
    std::vector<std::string> polja;
    if (linija.empty())
    {
        return polja;
    }

    std::string trenutno;
    for (char c : linija)
    {
        if (c == '|')
        {
            polja.push_back(dekodirajPolje(trenutno));
            trenutno.clear();
        }
        else
        {
            trenutno += c;
        }
    }

    polja.push_back(dekodirajPolje(trenutno));
    return polja;
}