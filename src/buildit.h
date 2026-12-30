#pragma once

#include <QByteArray>
#include <QDateTime>
#include <QObject>
#include <QQueue>
#include <QString>
#include <QStringList>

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

// gh repo list -vastaus (nameWithOwner, pushedAt): "alku"-hetken jälkeen muuttuneet, uusin ensin.
// ok = false, jos vastaus ei ole odotettu.
QStringList viimeisetRepot(const QByteArray &ghJson, const QDateTime &alku, bool *ok = nullptr);
bool kesken(BuildTila::Tila t);  // jonossa tai käynnissä

} // namespace buildit

// Hakee yhden repon tilan taustalla; tulos signaalina. Jokainen hae() tuottaa täsmälleen yhden
// valmis-signaalin. Yhtä aikaa on käynnissä enintään Rinnakkain gh-prosessia, loput jonossa.
class BuildHaku : public QObject
{
    Q_OBJECT
public:
    explicit BuildHaku(QObject *parent = nullptr);
    ~BuildHaku() override;  // keskeneräiset gh-haut pysäytetään hallitusti
    static constexpr int Rinnakkain = 6;
    void hae(const QString &repo, const QStringList &lisaehdot = {});
    // gh:n sijainti; oletus "gh" (PATH). Testit vaihtavat tämän.
    void setGh(const QString &ohjelma) { m_gh = ohjelma; }
    // Lisäehdot gh run listille, esim. vain onnistuneet mainin Build-ajot (Päivitä).
    void setSuodatin(const QStringList &ehdot) { m_suodatin = ehdot; }

signals:
    void valmis(const QString &repo, const BuildTila &tila);

private:
    QString m_gh = QStringLiteral("gh");
    QStringList m_suodatin;
    struct Pyynto
    {
        QString repo;
        QStringList ehdot;
    };
    QQueue<Pyynto> m_jono;
    int m_ajossa = 0;
    void seuraava();
    void kaynnista(const Pyynto &pyynto);
    void valmistui(const QString &repo, const BuildTila &tila);
};

// Omistajan viime aikoina muuttuneet repot (gh repo list), arkistoidut ja haarukat pois.
class RepoLuettelo : public QObject
{
    Q_OBJECT
public:
    explicit RepoLuettelo(QObject *parent = nullptr);
    ~RepoLuettelo() override;
    void hae(const QString &omistaja, const QDateTime &alku);
    void setGh(const QString &ohjelma) { m_gh = ohjelma; }

signals:
    void valmis(bool ok, const QStringList &repot);

private:
    QString m_gh = QStringLiteral("gh");
};
