#pragma once

#include "asetukset.h"

#include <QDateTime>
#include <QObject>
#include <QString>

// Päivitä (U): asennetun ohjelman vertailu repon uusimpaan onnistuneeseen buildiin ja repon oman
// hae-*.ps1-skriptin ajaminen. Sama haku kuin skripteissä: workflow Build, haara main, success.
namespace paivitykset {

struct Lahde
{
    QString repo;     // omistaja/nimi
    QString skripti;  // polku repossa, esim. scripts/hae-vihko.ps1
    QString tyonkulku = QStringLiteral("Build");  // workflow, jonka buildiin asennettua verrataan
    bool kelpaa() const { return !repo.isEmpty() && !skripti.isEmpty(); }
};

// Ohjelman repo kansiosta C:\dev\<nimi>\ (hae-*.ps1-skriptien oletuskansiot).
// Poikkeus: Lipaston repo on s2000591/photos.
Lahde ohjelmanLahde(const QString &kohde);
// Repoa vastaava skripti (Builds-rivin U): scripts/hae-<nimi>.ps1, photos -> hae-lipasto.ps1.
Lahde reponLahde(const QString &repo);

QString omistaja();  // GitHub-tili, jonka repoja Kotiruutu seuraa
// Koneella oleva hakuskripti, jos repossa ei ole omaa (Loimi): <kansio>/hae-<nimi>.bat, tyhjä = ei ole.
QString paikallinenSkripti(const QString &repo, const QString &kansio = QStringLiteral("C:/dev"));

enum class Tila { Tuntematon, AjanTasalla, Uudempi, EiAsennettu };
// Uudempi, jos uusin onnistunut build alkoi asennetun exen jälkeen (exe syntyy buildin aikana,
// joten oman buildinsa alkua myöhemmin ja seuraavan alkua aiemmin).
Tila vertaa(const QDateTime &exeMuokattu, const QDateTime &uusinBuildAlkoi);

} // namespace paivitykset

// Hakee repon skriptin GitHubista välimuistiin ja ajaa sen näkyvässä PowerShell-ikkunassa.
class SkriptinAjo : public QObject
{
    Q_OBJECT
public:
    explicit SkriptinAjo(QObject *parent = nullptr);
    void aja(const paivitykset::Lahde &lahde);
    void setGh(const QString &ohjelma) { m_gh = ohjelma; }
    void setKansio(const QString &kansio) { m_kansio = kansio; }  // testit
    void setPaikalliset(const QString &kansio) { m_paikalliset = kansio; }  // testit

signals:
    void valmis(const QString &repo, bool ok, const QString &viesti);

private:
    QString m_gh = QStringLiteral("gh");
    QString m_kansio;
    QString m_paikalliset = QStringLiteral("C:/dev");
};
