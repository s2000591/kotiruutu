#include "asetukset.h"
#include "teemat.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>

namespace asetukset {

QString oletusPolku()
{
    const QString kansio = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    return QDir(kansio).filePath(QStringLiteral("kotiruutu.json"));
}

QList<Kohde> oletusLinkit()
{
    // Järjestys: ensin se, mitä käyttäjä pyysi (sovellusten poisto), sitten kansiot, sitten muut.
    return {
        {QStringLiteral("Apps & features (uninstall)"), QStringLiteral("ms-settings:appsfeatures"), {}},
        {QStringLiteral("Programs and Features (classic)"), QStringLiteral("appwiz.cpl"), {}},
        {QStringLiteral("Downloads"), QStringLiteral("%USERPROFILE%\\Downloads"), {}},
        {QStringLiteral("VST3 plugins"), QStringLiteral("C:\\Program Files\\Common Files\\VST3"), {}},
        {QStringLiteral("C:\\dev"), QStringLiteral("C:\\dev"), {}},
        {QStringLiteral("Temp folder"), QStringLiteral("%TEMP%"), {}},
        {QStringLiteral("Sound settings (classic)"), QStringLiteral("mmsys.cpl"), {}},
        {QStringLiteral("Startup apps"), QStringLiteral("ms-settings:startupapps"), {}},
        {QStringLiteral("Storage"), QStringLiteral("ms-settings:storagesense"), {}},
        {QStringLiteral("Device Manager"), QStringLiteral("devmgmt.msc"), {}},
        {QStringLiteral("Environment variables"), QStringLiteral("rundll32.exe"),
         QStringLiteral("sysdm.cpl,EditEnvironmentVariables")},
    };
}

QList<Repo> oletusRepot()
{
    // Jonotiedostot niistä repoista, joiden käytäntö tiedetään; muihin F2:lla.
    return {
        {QStringLiteral("s2000591/photos"), QStringLiteral("docs/tiekartta.md")},
        {QStringLiteral("s2000591/pum"), QStringLiteral("docs/PALAUTE.md")},
        {QStringLiteral("s2000591/juniper"), QStringLiteral("docs/PALAUTE.md")},
        {QStringLiteral("s2000591/ullakko"), QStringLiteral("docs/tiekartta.md")},
        {QStringLiteral("s2000591/vihko"), {}},
        {QStringLiteral("s2000591/taikina"), {}},
        {QStringLiteral("s2000591/303"), {}},
        {QStringLiteral("s2000591/kirjasto"), {}},
        {QStringLiteral("s2000591/effects"), {}},
        {QStringLiteral("s2000591/newstuff"), {}},
        {QStringLiteral("s2000591/kotiruutu"), QStringLiteral("docs/tiekartta.md")},
    };
}

QList<Kohde> loydetytOhjelmat()
{
    QList<Kohde> tulos;
    // Omat ohjelmat hae-*.ps1-skriptien oletuskansioista.
    const QList<QPair<QString, QString>> omat = {
        {QStringLiteral("Lipasto"), QStringLiteral("C:/dev/lipasto/Lipasto.exe")},
        {QStringLiteral("Vihko"), QStringLiteral("C:/dev/vihko/Vihko.exe")},
        {QStringLiteral("Ullakko"), QStringLiteral("C:/dev/ullakko/Ullakko.exe")},
        {QStringLiteral("Loimi"), QStringLiteral("C:/dev/loimi/Loimi.exe")},
    };
    for (const auto &o : omat)
        if (QFileInfo::exists(o.second))
            tulos.append({o.first, QDir::toNativeSeparators(o.second), {}});

    // Renoise asentuu kansioon, jonka nimessä on versio ("Renoise 3.5.2"): uusin.
    const QDir ohjelmat(QStringLiteral("C:/Program Files"));
    QStringList renoiset = ohjelmat.entryList({QStringLiteral("Renoise*")}, QDir::Dirs, QDir::Name);
    for (auto it = renoiset.crbegin(); it != renoiset.crend(); ++it) {
        const QString exe = ohjelmat.filePath(*it + QStringLiteral("/Renoise.exe"));
        if (QFileInfo::exists(exe)) {
            tulos.append({QStringLiteral("Renoise"), QDir::toNativeSeparators(exe), {}});
            break;
        }
    }
    return tulos;
}

Sisalto oletukset()
{
    Sisalto s;
    s.ohjelmat = loydetytOhjelmat();
    s.linkit = oletusLinkit();
    s.repot = oletusRepot();
    return s;
}

static QList<Kohde> lueKohteet(const QJsonArray &a)
{
    QList<Kohde> tulos;
    for (const QJsonValue &v : a) {
        const QJsonObject o = v.toObject();
        Kohde k{o.value(QStringLiteral("name")).toString(), o.value(QStringLiteral("target")).toString(),
                o.value(QStringLiteral("arguments")).toString()};
        if (!k.kohde.isEmpty())
            tulos.append(k);
    }
    return tulos;
}

static QJsonArray kirjoitaKohteet(const QList<Kohde> &kohteet)
{
    QJsonArray a;
    for (const Kohde &k : kohteet) {
        QJsonObject o{{QStringLiteral("name"), k.nimi}, {QStringLiteral("target"), k.kohde}};
        if (!k.argumentit.isEmpty())
            o.insert(QStringLiteral("arguments"), k.argumentit);
        a.append(o);
    }
    return a;
}

Sisalto lue(const QString &polku, bool *ok, QString *virhe)
{
    if (ok)
        *ok = true;
    QFile f(polku);
    if (!f.exists())
        return oletukset();
    if (!f.open(QIODevice::ReadOnly)) {
        if (ok)
            *ok = false;
        if (virhe)
            *virhe = f.errorString();
        return oletukset();
    }
    QJsonParseError jv;
    const QJsonDocument d = QJsonDocument::fromJson(f.readAll(), &jv);
    if (jv.error != QJsonParseError::NoError || !d.isObject()) {
        if (ok)
            *ok = false;
        if (virhe)
            *virhe = jv.error != QJsonParseError::NoError ? jv.errorString() : QStringLiteral("not a JSON object");
        return oletukset();
    }
    const QJsonObject j = d.object();
    Sisalto s;
    s.ohjelmat = lueKohteet(j.value(QStringLiteral("apps")).toArray());
    s.linkit = lueKohteet(j.value(QStringLiteral("links")).toArray());
    for (const QJsonValue &v : j.value(QStringLiteral("repos")).toArray()) {
        const QJsonObject o = v.toObject();
        Repo r{o.value(QStringLiteral("repo")).toString(), o.value(QStringLiteral("queue")).toString()};
        if (!r.nimi.isEmpty())
            s.repot.append(r);
    }
    s.builditPaalla = j.value(QStringLiteral("modules")).toObject().value(QStringLiteral("builds")).toBool(true);
    s.teema = teemat::normalisoi(j.value(QStringLiteral("theme")).toString());
    const QJsonObject moduulit = j.value(QStringLiteral("modules")).toObject();
    s.muistioPaalla = moduulit.value(QStringLiteral("notes")).toBool(false);
    s.loydaRepot = moduulit.value(QStringLiteral("recentRepos")).toBool(true);
    s.latauksetPaalla = moduulit.value(QStringLiteral("downloads")).toBool(false);
    s.pikahakuPaalla = moduulit.value(QStringLiteral("quickSearch")).toBool(false);
    s.latauskansio = j.value(QStringLiteral("downloadsFolder")).toString();
    for (const QJsonValue &v : j.value(QStringLiteral("hiddenRepos")).toArray())
        if (!v.toString().isEmpty())
            s.piilotetut.append(v.toString());
    const QString mr = j.value(QStringLiteral("notesRepo")).toString();
    if (!mr.isEmpty())
        s.muistioRepo = mr;
    return s;
}

bool kirjoita(const QString &polku, const Sisalto &s, QString *virhe)
{
    QJsonArray repot;
    for (const Repo &r : s.repot) {
        QJsonObject o{{QStringLiteral("repo"), r.nimi}};
        if (!r.jono.isEmpty())
            o.insert(QStringLiteral("queue"), r.jono);
        repot.append(o);
    }
    const QJsonObject j{
        {QStringLiteral("version"), 1},
        {QStringLiteral("apps"), kirjoitaKohteet(s.ohjelmat)},
        {QStringLiteral("links"), kirjoitaKohteet(s.linkit)},
        {QStringLiteral("repos"), repot},
        {QStringLiteral("theme"), teemat::normalisoi(s.teema)},
        {QStringLiteral("notesRepo"), s.muistioRepo},
        {QStringLiteral("downloadsFolder"), s.latauskansio},
        {QStringLiteral("hiddenRepos"), QJsonArray::fromStringList(s.piilotetut)},
        {QStringLiteral("modules"), QJsonObject{{QStringLiteral("builds"), s.builditPaalla},
                                                {QStringLiteral("recentRepos"), s.loydaRepot},
                                                {QStringLiteral("notes"), s.muistioPaalla},
                                                {QStringLiteral("downloads"), s.latauksetPaalla},
                                                {QStringLiteral("quickSearch"), s.pikahakuPaalla}}},
    };
    QDir().mkpath(QFileInfo(polku).absolutePath());
    // QSaveFile: kirjoitus väliaikaistiedostoon ja vaihto vasta lopuksi, joten kaatuminen
    // kesken ei jätä puolikasta tiedostoa.
    QSaveFile f(polku);
    if (!f.open(QIODevice::WriteOnly)) {
        if (virhe)
            *virhe = f.errorString();
        return false;
    }
    f.write(QJsonDocument(j).toJson(QJsonDocument::Indented));
    if (!f.commit()) {
        if (virhe)
            *virhe = f.errorString();
        return false;
    }
    return true;
}

QString laajennaYmparisto(const QString &teksti)
{
    static const QRegularExpression re(QStringLiteral("%([A-Za-z_][A-Za-z0-9_()]*)%"));
    QString tulos;
    qsizetype alku = 0;
    auto it = re.globalMatch(teksti);
    while (it.hasNext()) {
        const auto m = it.next();
        tulos += teksti.mid(alku, m.capturedStart() - alku);
        const QString arvo = qEnvironmentVariable(m.captured(1).toLocal8Bit().constData());
        tulos += arvo.isEmpty() ? m.captured(0) : arvo;  // tuntematon jää ennalleen
        alku = m.capturedEnd();
    }
    tulos += teksti.mid(alku);
    return tulos;
}

QStringList jaaArgumentit(const QString &teksti)
{
    QStringList tulos;
    QString nykyinen;
    bool lainaus = false, onSana = false;
    for (const QChar c : teksti) {
        if (c == QLatin1Char('"')) {
            lainaus = !lainaus;
            onSana = true;
        } else if (c.isSpace() && !lainaus) {
            if (onSana)
                tulos.append(nykyinen);
            nykyinen.clear();
            onSana = false;
        } else {
            nykyinen += c;
            onSana = true;
        }
    }
    if (onSana)
        tulos.append(nykyinen);
    return tulos;
}

} // namespace asetukset
