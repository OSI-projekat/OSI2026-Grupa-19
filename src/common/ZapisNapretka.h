#pragma once

#include <ctime>
#include <string>

class ZapisNapretka
{
private:
    int id;
    int clanId;
    std::string trenerId;
    std::time_t datum;
    double tjelesnaMasa;
    double procenatMasti;
    double misicnaMasa;
    double obimGrudi;
    double obimStruka;
    double obimKukova;
    std::string planTreninga;

public:
    ZapisNapretka();
    ZapisNapretka(int id,
                  int clanId,
                  const std::string& trenerId,
                  std::time_t datum,
                  double tjelesnaMasa,
                  double procenatMasti,
                  double misicnaMasa,
                  double obimGrudi,
                  double obimStruka,
                  double obimKukova,
                  const std::string& planTreninga);

    int getId() const;
    int getClanId() const;
    const std::string& getTrenerId() const;
    std::time_t getDatum() const;
    double getTjelesnaMasa() const;
    double getProcenatMasti() const;
    double getMisicnaMasa() const;
    double getObimGrudi() const;
    double getObimStruka() const;
    double getObimKukova() const;
    const std::string& getPlanTreninga() const;

    void setId(int noviId);
    void setClanId(int noviClanId);
    void setTrenerId(const std::string& noviTrenerId);
    void setDatum(std::time_t noviDatum);
    void setTjelesnaMasa(double novaTjelesnaMasa);
    void setProcenatMasti(double noviProcenatMasti);
    void setMisicnaMasa(double novaMisicnaMasa);
    void setObimGrudi(double noviObimGrudi);
    void setObimStruka(double noviObimStruka);
    void setObimKukova(double noviObimKukova);
    void setPlanTreninga(const std::string& noviPlanTreninga);

    std::string uRed() const;
    static ZapisNapretka izReda(const std::string& linija);
};
