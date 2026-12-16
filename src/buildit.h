#pragma once

#include <QByteArray>
#include <QDateTime>
#include <QObject>
#include <QString>

// Repon viimeisimmän GitHub Actions -ajon tila. Haetaan GitHub CLI:llä (gh run list), joten
// kotiruutu ei tallenna tunnuksia: gh käyttää omaa kirjautumistaan (gh auth login).
struct BuildTila
{
    enum class Tila { Haetaan, Onnistui, Epaonnistui, Kaynnissa, Jonossa, Peruttu, EiAjoja, Virhe };

    Tila tila = Tila::Haetaan;
    QString otsikko;   // commitin tai ajon otsikko
    QString haara;
    QString tyonkulku; // workflow-nimi
    QString osoite;    // ajon sivu GitHubissa
    QDateTime aika;    // ajon alku (UTC)
    QString virhe;     // kun tila == Virhe
};

namespace buildit {

// gh run list --json status,conclusion,displayTitle,headBranch,workflowName,createdAt,url
QByteArray ghKentat();
BuildTila jasenna(const QByteArray &ghJson);

QString tilanMerkki(BuildTila::Tila t);  // ✓ ✗ … (näkyy listassa)
QString tilanNimi(BuildTila::Tila t);
QString ika(const QDateTime &aika, const QDateTime &nyt);  // "5 min ago", "3 h ago", "2 d ago"

} // namespace buildit

// Hakee yhden repon tilan taustalla; tulos signaalina. Useat haut voivat olla käynnissä
// yhtä aikaa (yksi gh-prosessi per repo).
class BuildHaku : public QObject
{
    Q_OBJECT
public:
    explicit BuildHaku(QObject *parent = nullptr);
    ~BuildHaku() override;  // keskeneräiset gh-haut pysäytetään hallitusti
    void hae(const QString &repo);
    // gh:n sijainti; oletus "gh" (PATH). Testit vaihtavat tämän.
    void setGh(const QString &ohjelma) { m_gh = ohjelma; }
    // Lisäehdot gh run listille, esim. vain onnistuneet mainin Build-ajot (Päivitä).
    void setSuodatin(const QStringList &ehdot) { m_suodatin = ehdot; }

signals:
    void valmis(const QString &repo, const BuildTila &tila);

private:
    QString m_gh = QStringLiteral("gh");
    QStringList m_suodatin;
};
