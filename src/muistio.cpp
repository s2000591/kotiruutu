#include "muistio.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>
#include <QTime>
#include <QTimer>
#include <QUrl>

namespace {
const QString TilaTiedosto = QStringLiteral(".kotiruutu-tila.json");

QString koodaaPolku(const QString &nimi)
{
    return QString::fromLatin1(QUrl::toPercentEncoding(nimi));
}
} // namespace

Muistio::Muistio(QObject *parent) : QObject(parent), m_ajastin(new QTimer(this))
{
    m_ajastin->setSingleShot(true);
    m_ajastin->setInterval(5000);
    connect(m_ajastin, &QTimer::timeout, this, &Muistio::synkronoi);
}

Muistio::~Muistio()
{
    for (QProcess *p : findChildren<QProcess *>()) {
        p->disconnect(this);
        p->kill();
        p->waitForFinished(1000);
    }
}

void Muistio::setKansio(const QString &kansio)
{
    m_kansio = kansio;
}

void Muistio::setViive(int ms)
{
    m_ajastin->setInterval(ms);
}

const Muistio::Tiedosto *Muistio::tiedosto(const QString &nimi) const
{
    for (const Tiedosto &t : m_tiedostot)
        if (t.nimi == nimi)
            return &t;
    return nullptr;
}

Muistio::Tiedosto *Muistio::etsi(const QString &nimi)
{
    for (Tiedosto &t : m_tiedostot)
        if (t.nimi == nimi)
            return &t;
    return nullptr;
}

QString Muistio::normalisoiNimi(const QString &nimi)
{
    static const QRegularExpression kielletyt(QStringLiteral("[\\\\/:*?\"<>|\\x00-\\x1f]"));
    QString n = nimi.trimmed();
    n.replace(kielletyt, QStringLiteral("-"));
    while (n.startsWith(QLatin1Char('.')))
        n.remove(0, 1);
    if (!n.isEmpty() && !onMuistiinpano(n))
        n += QStringLiteral(".md");
    return n;
}

bool Muistio::kelpaaNimeksi(const QString &nimi)
{
    const QString n = normalisoiNimi(nimi);
    return n.size() > 3 && n.size() <= 100 && n != TilaTiedosto;
}

bool Muistio::onMuistiinpano(const QString &tiedostonimi)
{
    const QString p = tiedostonimi.toLower();
    return p.endsWith(QLatin1String(".md")) || p.endsWith(QLatin1String(".txt"));
}

QString Muistio::ristiriitaNimi(const QString &nimi, const QDateTime &aika)
{
    const QFileInfo fi(nimi);
    return QStringLiteral("%1 (conflict %2).%3")
        .arg(fi.completeBaseName(), aika.toString(QStringLiteral("yyyy-MM-dd HHmm")), fi.suffix());
}

void Muistio::lataaValimuisti()
{
    if (m_kansio.isEmpty())
        m_kansio = QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation))
                       .filePath(QStringLiteral("muistio/") + QString(m_repo).replace(QLatin1Char('/'), QLatin1Char('_')));
    m_tiedostot.clear();
    m_poistettavat.clear();
    QFile f(QDir(m_kansio).filePath(TilaTiedosto));
    if (f.open(QIODevice::ReadOnly)) {
        const QJsonObject j = QJsonDocument::fromJson(f.readAll()).object();
        const QJsonObject tiedostot = j.value(QStringLiteral("files")).toObject();
        for (auto it = tiedostot.begin(); it != tiedostot.end(); ++it) {
            Tiedosto t;
            t.nimi = it.key();
            t.sha = it.value().toObject().value(QStringLiteral("sha")).toString();
            t.muokattu = it.value().toObject().value(QStringLiteral("modified")).toBool();
            QFile s(QDir(m_kansio).filePath(t.nimi));
            if (s.open(QIODevice::ReadOnly))
                t.teksti = QString::fromUtf8(s.readAll());
            m_tiedostot.append(t);
        }
        const QJsonObject poistetut = j.value(QStringLiteral("deleted")).toObject();
        for (auto it = poistetut.begin(); it != poistetut.end(); ++it)
            m_poistettavat.insert(it.key(), it.value().toString());
    }
    std::sort(m_tiedostot.begin(), m_tiedostot.end(),
              [](const Tiedosto &a, const Tiedosto &b) { return a.nimi.compare(b.nimi, Qt::CaseInsensitive) < 0; });
    emit muuttui();
}

void Muistio::tallennaValimuisti()
{
    if (m_kansio.isEmpty())
        return;
    QDir d(m_kansio);
    d.mkpath(QStringLiteral("."));
    QJsonObject tiedostot;
    for (const Tiedosto &t : m_tiedostot) {
        tiedostot.insert(t.nimi, QJsonObject{{QStringLiteral("sha"), t.sha}, {QStringLiteral("modified"), t.muokattu}});
        QSaveFile s(d.filePath(t.nimi));
        if (s.open(QIODevice::WriteOnly)) {
            s.write(t.teksti.toUtf8());
            s.commit();
        }
    }
    // Välimuistista pois muistiinpanot, joita ei enää ole.
    for (const QString &n : d.entryList(QDir::Files)) {
        if (n == TilaTiedosto || !onMuistiinpano(n))
            continue;
        if (!tiedosto(n))
            d.remove(n);
    }
    QJsonObject poistetut;
    for (auto it = m_poistettavat.begin(); it != m_poistettavat.end(); ++it)
        poistetut.insert(it.key(), it.value());
    QSaveFile f(d.filePath(TilaTiedosto));
    if (f.open(QIODevice::WriteOnly)) {
        f.write(QJsonDocument(QJsonObject{{QStringLiteral("repo"), m_repo},
                                          {QStringLiteral("files"), tiedostot},
                                          {QStringLiteral("deleted"), poistetut}})
                    .toJson(QJsonDocument::Indented));
        f.commit();
    }
}

void Muistio::gh(const QStringList &args, const QByteArray &syote, Takaisin takaisin)
{
    ++m_kesken;
    auto *p = new QProcess(this);
    connect(p, &QProcess::errorOccurred, this, [this, p, takaisin](QProcess::ProcessError e) {
        if (e != QProcess::FailedToStart)
            return;
        p->deleteLater();
        takaisin(-1, {}, QByteArrayLiteral("GitHub CLI not found: winget install GitHub.cli, then gh auth login"));
        valmisYksi();
    });
    connect(p, &QProcess::finished, this, [this, p, takaisin](int koodi, QProcess::ExitStatus) {
        p->deleteLater();
        takaisin(koodi, p->readAllStandardOutput(), p->readAllStandardError());
        valmisYksi();
    });
    p->start(m_gh, args);
    if (!syote.isEmpty()) {
        p->write(syote);
    }
    p->closeWriteChannel();
}

void Muistio::synkronoi()
{
    m_ajastin->stop();
    if (m_kesken > 0) {
        m_uudelleen = true;
        return;
    }
    m_virhe = false;
    emit tila(QStringLiteral("Syncing notes…"), false);
    ++m_kesken;  // koko kierros; vapautuu listan käsittelyn jälkeen

    const auto poistot = m_poistettavat;
    for (auto it = poistot.begin(); it != poistot.end(); ++it)
        poistaEtana(it.key(), it.value());

    gh({QStringLiteral("api"), QStringLiteral("repos/%1/contents/").arg(m_repo)}, {},
       [this](int koodi, const QByteArray &ulos, const QByteArray &virhe) {
           if (koodi == 0) {
               kasitteleLista(ulos);
           } else if (virhe.contains("empty")) {
               kasitteleLista(QByteArrayLiteral("[]"));  // tyhjä repo: ensimmäinen lähetys luo sen sisällön
           } else {
               m_virhe = true;
               QString v = QString::fromUtf8(virhe).trimmed().section(QLatin1Char('\n'), 0, 0);
               if (v.contains(QLatin1String("Not Found")))
                   v = QStringLiteral("Repository %1 not found: create it on GitHub (private, empty)").arg(m_repo);
               emit tila(QStringLiteral("Notes offline: %1").arg(v), true);
           }
       });
    valmisYksi();
}

void Muistio::kasitteleLista(const QByteArray &json)
{
    QHash<QString, QString> eta;
    for (const QJsonValue &v : QJsonDocument::fromJson(json).array()) {
        const QJsonObject o = v.toObject();
        const QString nimi = o.value(QStringLiteral("name")).toString();
        if (o.value(QStringLiteral("type")).toString() == QLatin1String("file") && onMuistiinpano(nimi))
            eta.insert(nimi, o.value(QStringLiteral("sha")).toString());
    }

    const QList<Tiedosto> omat = m_tiedostot;
    for (const Tiedosto &oma : omat) {
        const QString etaSha = eta.value(oma.nimi);
        if (etaSha.isEmpty()) {
            if (oma.sha.isEmpty() || oma.muokattu) {
                if (Tiedosto *t = etsi(oma.nimi))
                    t->sha.clear();
                laheta(oma.nimi);  // uusi tai muokattu: lähetetään (myös jos etäältä poistettu)
            } else {
                m_tiedostot.removeIf([&](const Tiedosto &t) { return t.nimi == oma.nimi; });
            }
        } else if (etaSha == oma.sha) {
            if (oma.muokattu)
                laheta(oma.nimi);
        } else if (!oma.muokattu) {
            haeSisalto(oma.nimi, etaSha);
        } else {
            // Kumpikin muuttui: oma talteen uudeksi muistiinpanoksi, alkuperäinen etäversioksi.
            Tiedosto kopio;
            kopio.nimi = ristiriitaNimi(oma.nimi, QDateTime::currentDateTime());
            kopio.teksti = oma.teksti;
            kopio.muokattu = true;
            m_tiedostot.append(kopio);
            if (Tiedosto *t = etsi(oma.nimi))
                t->muokattu = false;
            haeSisalto(oma.nimi, etaSha);
            laheta(kopio.nimi);
            emit tila(QStringLiteral("Both sides changed %1: your version saved as %2").arg(oma.nimi, kopio.nimi), true);
        }
    }
    for (auto it = eta.begin(); it != eta.end(); ++it)
        if (!tiedosto(it.key()) && !m_poistettavat.contains(it.key())) {
            m_tiedostot.append(Tiedosto{it.key(), QString(), QString(), false});
            haeSisalto(it.key(), it.value());
        }
    std::sort(m_tiedostot.begin(), m_tiedostot.end(),
              [](const Tiedosto &a, const Tiedosto &b) { return a.nimi.compare(b.nimi, Qt::CaseInsensitive) < 0; });
    tallennaValimuisti();
    emit muuttui();
}

void Muistio::haeSisalto(const QString &nimi, const QString &sha)
{
    gh({QStringLiteral("api"), QStringLiteral("repos/%1/contents/%2").arg(m_repo, koodaaPolku(nimi))}, {},
       [this, nimi, sha](int koodi, const QByteArray &ulos, const QByteArray &virhe) {
           if (koodi != 0) {
               m_virhe = true;
               emit tila(QStringLiteral("Could not read %1: %2").arg(nimi, QString::fromUtf8(virhe).trimmed()), true);
               return;
           }
           const QJsonObject o = QJsonDocument::fromJson(ulos).object();
           Tiedosto *t = etsi(nimi);
           if (!t)
               return;
           const QString teksti =
               QString::fromUtf8(QByteArray::fromBase64(o.value(QStringLiteral("content")).toString().toLatin1()));
           if (t->muokattu) {
               // Käyttäjä kirjoitti haun aikana: oma versio talteen ristiriitakopioksi.
               m_tiedostot.append(Tiedosto{ristiriitaNimi(nimi, QDateTime::currentDateTime()), QString(), t->teksti, true});
               t = etsi(nimi);
               laheta(m_tiedostot.last().nimi);
           }
           t->teksti = teksti;
           t->sha = o.value(QStringLiteral("sha")).toString(sha);
           t->muokattu = false;
           tallennaValimuisti();
           emit muuttui();
       });
}

void Muistio::laheta(const QString &nimi)
{
    const Tiedosto *t = tiedosto(nimi);
    if (!t)
        return;
    const QString lahetetty = t->teksti;
    QJsonObject runko{{QStringLiteral("message"), QStringLiteral("Kotiruutu: %1").arg(nimi)},
                      {QStringLiteral("content"), QString::fromLatin1(lahetetty.toUtf8().toBase64())}};
    if (!t->sha.isEmpty())
        runko.insert(QStringLiteral("sha"), t->sha);
    gh({QStringLiteral("api"), QStringLiteral("-X"), QStringLiteral("PUT"),
        QStringLiteral("repos/%1/contents/%2").arg(m_repo, koodaaPolku(nimi)), QStringLiteral("--input"),
        QStringLiteral("-")},
       QJsonDocument(runko).toJson(QJsonDocument::Compact),
       [this, nimi, lahetetty](int koodi, const QByteArray &ulos, const QByteArray &virhe) {
           Tiedosto *t = etsi(nimi);
           if (koodi != 0) {
               // Väärä sha (joku muutti välissä): uusi kierros ratkaisee ristiriidan.
               if (virhe.contains("409") || virhe.contains("does not match") || virhe.contains("422"))
                   m_uudelleen = true;
               else {
                   m_virhe = true;
                   emit tila(QStringLiteral("Could not save %1: %2").arg(nimi, QString::fromUtf8(virhe).trimmed()), true);
               }
               return;
           }
           if (!t)
               return;
           t->sha = QJsonDocument::fromJson(ulos).object().value(QStringLiteral("content")).toObject()
                        .value(QStringLiteral("sha")).toString();
           t->muokattu = t->teksti != lahetetty;  // kirjoitettiin lisää lähetyksen aikana
           if (t->muokattu)
               m_ajastin->start();
           tallennaValimuisti();
       });
}

void Muistio::poistaEtana(const QString &nimi, const QString &sha)
{
    gh({QStringLiteral("api"), QStringLiteral("-X"), QStringLiteral("DELETE"),
        QStringLiteral("repos/%1/contents/%2").arg(m_repo, koodaaPolku(nimi)), QStringLiteral("-f"),
        QStringLiteral("message=Kotiruutu: delete %1").arg(nimi), QStringLiteral("-f"), QStringLiteral("sha=%1").arg(sha)},
       {}, [this, nimi](int koodi, const QByteArray &, const QByteArray &virhe) {
           // Onnistui tai oli jo poistettu / muuttunut: ei yritetä uudelleen. Muuttunut versio
           // tulee takaisin listaan seuraavalla kierroksella (mitään ei kadoteta).
           if (koodi == 0 || virhe.contains("404") || virhe.contains("Not Found") || virhe.contains("409"))
               m_poistettavat.remove(nimi);
           tallennaValimuisti();
       });
}

void Muistio::valmisYksi()
{
    if (--m_kesken > 0)
        return;
    m_kesken = 0;
    tallennaValimuisti();
    if (m_uudelleen) {
        m_uudelleen = false;
        QTimer::singleShot(0, this, &Muistio::synkronoi);
        return;
    }
    if (!m_virhe)
        emit tila(QStringLiteral("Notes synced %1").arg(QTime::currentTime().toString(QStringLiteral("HH:mm"))), false);
    emit synkronoitu();
}

void Muistio::asetaTeksti(const QString &nimi, const QString &teksti)
{
    Tiedosto *t = etsi(nimi);
    if (!t || t->teksti == teksti)
        return;
    t->teksti = teksti;
    t->muokattu = true;
    tallennaValimuisti();
    m_ajastin->start();
}

bool Muistio::uusi(const QString &nimi, QString *virhe)
{
    const QString n = normalisoiNimi(nimi);
    if (!kelpaaNimeksi(n)) {
        if (virhe)
            *virhe = QStringLiteral("Not a valid name");
        return false;
    }
    if (tiedosto(n)) {
        if (virhe)
            *virhe = QStringLiteral("A note named %1 already exists").arg(n);
        return false;
    }
    m_poistettavat.remove(n);
    m_tiedostot.append(Tiedosto{n, QString(), QString(), true});
    std::sort(m_tiedostot.begin(), m_tiedostot.end(),
              [](const Tiedosto &a, const Tiedosto &b) { return a.nimi.compare(b.nimi, Qt::CaseInsensitive) < 0; });
    tallennaValimuisti();
    m_ajastin->start();
    emit muuttui();
    return true;
}

void Muistio::poista(const QString &nimi)
{
    const Tiedosto *t = tiedosto(nimi);
    if (!t)
        return;
    if (!t->sha.isEmpty())
        m_poistettavat.insert(nimi, t->sha);  // GitHubin historiaan jää versio talteen
    m_tiedostot.removeIf([&](const Tiedosto &x) { return x.nimi == nimi; });
    tallennaValimuisti();
    m_ajastin->start();
    emit muuttui();
}

bool Muistio::nimeaUudelleen(const QString &vanha, const QString &uusiNimi, QString *virhe)
{
    const Tiedosto *t = tiedosto(vanha);
    if (!t)
        return false;
    const QString teksti = t->teksti;
    if (!uusi(uusiNimi, virhe))
        return false;
    asetaTeksti(normalisoiNimi(uusiNimi), teksti);
    poista(vanha);
    return true;
}
