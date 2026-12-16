#pragma once

#include <QByteArray>
#include <QDateTime>
#include <QHash>
#include <QList>
#include <QObject>
#include <QString>

#include <functional>

class QProcess;
class QTimer;

// Muistio-moduuli (docs/suunnitelma.md, osa 6): muistiinpanot .md-tiedostoina GitHub-repon
// juuressa. Kotiruutu lukee ja kirjoittaa ne gh:lla, Claude lukee ja kirjoittaa samaa repoa
// suoraan. Paikallinen kopio (välimuisti) pitää muistion käytössä ilman verkkoa.
//
// Synkronointi (synkronoi()):
//  - etä muuttui, oma ei     -> haetaan etäversio
//  - oma muuttui, etä ei     -> lähetetään oma
//  - kumpikin muuttui        -> etäversio otetaan, oma tallennetaan uudeksi muistiinpanoksi
//                               "<nimi> (conflict pvm klo).md" (mitään ei kadoteta)
//  - etä poistettu, oma ei muuttunut -> poistetaan paikallisesti
class Muistio : public QObject
{
    Q_OBJECT
public:
    struct Tiedosto
    {
        QString nimi;     // tiedostonimi repon juuressa, esim. "Tallennusikkuna.md"
        QString sha;      // etäversio, johon oma pohjautuu (tyhjä = ei vielä lähetetty)
        QString teksti;
        bool muokattu = false;  // odottaa lähetystä
    };

    explicit Muistio(QObject *parent = nullptr);
    ~Muistio() override;

    void setRepo(const QString &repo) { m_repo = repo; }
    QString repo() const { return m_repo; }
    void setGh(const QString &ohjelma) { m_gh = ohjelma; }
    void setKansio(const QString &kansio);  // välimuisti; oletus %APPDATA%/…/muistio
    QString kansio() const { return m_kansio; }
    void setViive(int ms);                  // kirjoittamisesta lähetykseen, oletus 5 s

    const QList<Tiedosto> &tiedostot() const { return m_tiedostot; }
    const Tiedosto *tiedosto(const QString &nimi) const;
    bool kesken() const { return m_kesken > 0; }

    void lataaValimuisti();
    void synkronoi();
    void asetaTeksti(const QString &nimi, const QString &teksti);  // tallentaa heti paikallisesti
    bool uusi(const QString &nimi, QString *virhe = nullptr);
    void poista(const QString &nimi);
    bool nimeaUudelleen(const QString &vanha, const QString &uusi, QString *virhe = nullptr);

    // Apufunktiot (testattavissa)
    static QString normalisoiNimi(const QString &nimi);  // lisää .md, poistaa kielletyt merkit
    static bool kelpaaNimeksi(const QString &nimi);
    static bool onMuistiinpano(const QString &tiedostonimi);  // .md / .txt
    static QString ristiriitaNimi(const QString &nimi, const QDateTime &aika);

signals:
    void muuttui();  // lista tai sisältö muuttui (näkymä päivittää)
    void tila(const QString &viesti, bool virhe);
    void synkronoitu();

private:
    using Takaisin = std::function<void(int koodi, const QByteArray &ulos, const QByteArray &virhe)>;
    void gh(const QStringList &args, const QByteArray &syote, Takaisin takaisin);
    void kasitteleLista(const QByteArray &json);
    void haeSisalto(const QString &nimi, const QString &sha);
    void laheta(const QString &nimi);
    void poistaEtana(const QString &nimi, const QString &sha);
    void valmisYksi();
    void tallennaValimuisti();
    Tiedosto *etsi(const QString &nimi);

    QString m_repo = QStringLiteral("s2000591/muistio");
    QString m_gh = QStringLiteral("gh");
    QString m_kansio;
    QList<Tiedosto> m_tiedostot;
    QHash<QString, QString> m_poistettavat;  // nimi -> sha (poistettu omalla koneella)
    QTimer *m_ajastin;
    int m_kesken = 0;
    bool m_virhe = false;
    bool m_uudelleen = false;  // synkronoi uudestaan, kun nykyinen valmistuu
};
