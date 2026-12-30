#pragma once

#include <QList>
#include <QString>
#include <QStringList>

// Yksi käynnistettävä asia: ohjelma, kansio, Windowsin asetussivu (ms-settings:), ohjauspaneelin
// osa (.cpl), hallintakonsoli (.msc), pikakuvake (.lnk) tai verkko-osoite.
struct Kohde
{
    QString nimi;
    QString kohde;       // polku tai osoite; %YMPARISTOMUUTTUJAT% laajennetaan käynnistettäessä
    QString argumentit;  // vapaaehtoinen, välilyönnein erotettu (lainausmerkit ryhmittelevät)

    bool operator==(const Kohde &o) const
    {
        return nimi == o.nimi && kohde == o.kohde && argumentit == o.argumentit;
    }
};

// GitHub-repo, jonka viimeisin Actions-ajo näytetään. Jono = repon tiedosto, johon ideat ja
// palaute kirjataan (esim. docs/PALAUTE.md), avataan GitHubissa.
struct Repo
{
    QString nimi;  // omistaja/nimi
    QString jono;  // polku repossa, tyhjä = ei jonotiedostoa

    bool operator==(const Repo &o) const { return nimi == o.nimi && jono == o.jono; }
};

struct Sisalto
{
    QList<Kohde> ohjelmat;
    QList<Kohde> linkit;
    QList<Repo> repot;
    bool builditPaalla = true;  // Builds-moduuli (docs/suunnitelma.md)
    bool loydaRepot = true;     // Builds: viime aikoina muuttuneet repot listaan itsestään (N)
    QStringList piilotetut;     // Builds: itsestään löytyneet, jotka käyttäjä poisti (Del)
    QString teema = QStringLiteral("light");  // light / dark / system (teemat.h)
    bool muistioPaalla = false;  // Notes-moduuli (oletuksena pois)
    QString muistioRepo = QStringLiteral("s2000591/muistio");
    bool latauksetPaalla = false;  // Downloads-moduuli (v0.7.0, oletuksena pois)
    bool pikahakuPaalla = false;   // Quick search -moduuli (v0.8.0, oletuksena pois)
    QString latauskansio;          // tyhjä = käyttäjän Lataukset
};

namespace asetukset {

// Oletussijainti: %APPDATA%/Attic Workshop/Kotiruutu/kotiruutu.json
QString oletusPolku();

QList<Kohde> oletusLinkit();
QList<Repo> oletusRepot();
// Ensimmäisellä käynnistyksellä löytyvät omat ohjelmat (C:\dev\<nimi>, Renoise).
QList<Kohde> loydetytOhjelmat();
Sisalto oletukset();

// Lukee tiedoston. Jos tiedostoa ei ole, palauttaa oletukset ja ok = true.
// Rikkinäisestä tiedostosta virhe (ok = false), jolloin tiedostoa ei saa korvata huomaamatta.
Sisalto lue(const QString &polku, bool *ok = nullptr, QString *virhe = nullptr);
bool kirjoita(const QString &polku, const Sisalto &s, QString *virhe = nullptr);

QString laajennaYmparisto(const QString &teksti);
QStringList jaaArgumentit(const QString &teksti);

} // namespace asetukset
